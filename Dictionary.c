//-----------------------------------------------------------------------------
// Hans Chalmers
// hchalmer
// 2026 Winter CSE101 PA5
// Dictionary.c
// Implementaiton of Dictionary ADT
//-----------------------------------------------------------------------------

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h> 
#include <string.h>
#include <inttypes.h>
#include <assert.h>
#include <stdbool.h>

typedef const char* keyType; // key type, immutable strings
typedef int valType; // val type, int 
typedef uint64_t codeType; // hash code type, uint64_t

// Constants for table array (sparse, indices to data array) 
const size_t TableInitialSize = 8; 
const double TableLoadFactorThreshold = 0.67; 
const int TableExpandFactor1 = 4; 
const int TableExpandFactor2 = 2; 
const int TableSizeThreshold = 50000; 
const int TableEmpty = 0; 
const int TableDeleted = -1; 

// Constants for data array (dense, dictionary data) 
const size_t DataInitialSize = 1; 
const double DataExpandFactor = 1.5; 
const double DataDensityThreshold = 0.8; 
const keyType DataEmpty = NULL; 
const char dummy[] = {255, 0};       // array is const 
const keyType DataDeleted = dummy;   // pointer is const 

// structs --------------------------------------------------------------------

typedef struct ElementObj{
    keyType key; // key
    valType val; // val
    codeType code; // hash (key)
} ElementObj;

typedef struct ElementObj* Element;

typedef struct DictionaryObj{
    // sparse array (hash table)
    int64_t* table;
    size_t tableSize; 
    double loadFactor; 

    // dense array (data array)
    Element* data;
    uint64_t dataSize;
    uint64_t nextIndex;

    // other 
    uint64_t numPairs;
    uint64_t numDeleted;
    double density; // #pairs / (#pairs + #deletions)
    
} DictionaryObj;

typedef struct DictionaryObj* Dictionary;



// Required Helper functions =======================================================

// hash()
// Returns the hash code for key k.
codeType hash(keyType k) {
    codeType magicNumber1 = 0xcbf29ce484222325;
    codeType magicNumber2 = 0x100000001b3;
    codeType result = magicNumber1;

    codeType nextChar = *k;          // get 1st char in k

    while( nextChar ) {              // while not at end of k
        result ^= nextChar;          //    result = result (exor) nextChar
        result *= magicNumber2;      //    result = result * magicNumber2
        nextChar = *(++k);           //    get next char
    }

    return result;
}

// probe()
// Returns the ith term in the probe sequence for code.
size_t probe(codeType code, size_t tbl_size, size_t i) {

    codeType h1 = code & (tbl_size-1);              // code % tbl_size
    codeType h2 = 2*(code & (tbl_size/2 - 1)) + 1;  // 2*(code % tbl_size/2) + 1

    return (h1 + i*h2) & (tbl_size-1);              // (h1 + i*h2) % tbl_size
}


// Optional Helper functions ---------------------------------------------------

// expandData()
// Expands length of array D->data, leaving contents unchanged.
void expandData(Dictionary D){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: expandData(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }

    // calculate new size
    uint64_t oldSize = (uint64_t)D->dataSize; 
    uint64_t newSize = (uint64_t)(DataExpandFactor * oldSize);
    if (newSize < oldSize || oldSize == 1){ newSize = oldSize + 1; }
    
    //printf("oldSize=%" PRIu64 ", newSize=%" PRIu64 "\n",
    //   oldSize, newSize);
    // allocate new data array 
    Element* newData = realloc(D->data,  newSize * sizeof(Element));
    assert (newData != NULL);

    for (size_t i = oldSize; i < newSize; i++){
        newData[i] = NULL;
    }

    D->data = newData;
    D->dataSize = newSize; 
    D->density = (double)D->numPairs / (D->numPairs + D->numDeleted); 

}

// compactData()
// Removes the deleted elements from array D->data, making its entries contiguious,
// and sets D->dataDensity equal to 1.
void compactData(Dictionary D){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: compactData(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }

    size_t newSize = D->numPairs + 1; 
    Element* newData = calloc(newSize, sizeof(Element));
    assert (newData != NULL);

    uint64_t newIndex = 1;

    for (uint64_t i = 1; i < D->nextIndex; i++){
        Element E = D->data[i];

        if (E != NULL && E->key != NULL && E->key != DataDeleted){
            newData[newIndex++] = E;
        }
    }

    free(D->data);

    D->data = newData;
    D->dataSize = newSize; 
    D->density = 1.0; 
    D->nextIndex = newIndex;
    D->numDeleted = 0; 
    
}

// findSlot()
// Steps through the probe sequence for code=hash(k).
// If the Dictionary contains key k, returns the slot in D->table
// containing the index of key k in D->data.
// Otherwise, returns the first slot in D->table that contains either
// the special value TableEmpty or the special value TableDeleted.
uint64_t findSlot(Dictionary D, keyType k, codeType code){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: findSlot(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }
    
    uint64_t firstDeleted = TableEmpty; 

    for (uint64_t i = 0; i < D->tableSize; i++){

        uint64_t slot = probe(code, D->tableSize, i);
        uint64_t index = D->table[slot];
        

        if (index == TableEmpty) return (firstDeleted != TableEmpty) ? firstDeleted : slot ; 

        if (index == TableDeleted){
            if (firstDeleted == TableEmpty){
                firstDeleted = slot;
            }
            continue;
        }

        if (!strcmp(D->data[index]->key, k)) return slot; 
    }

    fprintf(stderr, "Dictionary Error: findSlot(): table full");
    exit(EXIT_FAILURE);
}

// insertIndex()
// Steps through the probe sequence for code and inserts idx into the first
// slot in array T (of length m) at which either the special value TableEmpty
// or the special value TableDeleted are found.
void insertIndex(int64_t* T, size_t m, size_t idx, codeType code){
    for (size_t i = 0; i < m; i++){
        size_t slot = probe(code, m, i);

        if (T[slot] == TableEmpty || T[slot] == TableDeleted){
            T[slot] = idx;
            return; 
        }
    }

    fprintf(stderr, "Dictionary Error: insertIndex(): table full");
    exit(EXIT_FAILURE);

}


// expandTable()
// Expands length of array D->table.
// If tableSize<TableSizeThreshold, increases size by TableExpandFactor1,
// otherwise increases size by TableExpandFactor2.
// Re-inserts indices of D->data into D->table.
void expandTable(Dictionary D){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: expandTable(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }

    // compact data array if needed 
    if (D->density < DataDensityThreshold){
        compactData(D);
    }
    
    // calculate new size
    size_t oldSize = D->tableSize;
    size_t newSize; 

    if (D->tableSize < TableSizeThreshold){ newSize = oldSize * TableExpandFactor1; }
    else { newSize = oldSize * TableExpandFactor2; }

    // initialize new table 
    int64_t* T = calloc(newSize, sizeof(int64_t));
    assert(T != NULL);

    for (size_t i = 0; i < newSize; i++){
        T[i] = TableEmpty; 
    }

    // insert to new table 
    for (uint64_t i = 1; i < D->nextIndex; i++){
        Element E = D->data[i];
        if (E != NULL && E->key != NULL && E->key != DataDeleted){ 
            insertIndex(T, newSize, i, E->code);
        }
    }
    
    // free 
    free(D->table);

    D->table = T; 
    D->tableSize = newSize;
    D->loadFactor = (double)D->numPairs / D->tableSize;
    
}

// Constructors-Destructors ---------------------------------------------------

// newElement()
// constructs a new Element 
Element newElement(keyType key, valType val){
    // initialize element object 
    Element E = malloc(sizeof(ElementObj));
    assert(E != NULL);

    E->key = strdup(key);
    assert(E->key != NULL);
    E->val = val;
    E->code = hash(key);

    return E;
}

// freeElement()
// Frees heap memory associated with *pE, and sets *pE to NULL.
void freeElement(Element* pE){
    if (pE == NULL || *pE == NULL) return; 
    Element E = *pE; 
    if (E->key != NULL && E->key != DataDeleted) free((char*)E->key);
    
    free(E);
    *pE = NULL; 
}

// newDictionary()
// Constructs a new empty Dictionary.
Dictionary newDictionary(void){
    // initialize Dictionary
    Dictionary D = malloc(sizeof(DictionaryObj)); 
    assert(D != NULL);
    
    // initialize table
    D->tableSize = TableInitialSize; 
    D->table = calloc(D->tableSize, sizeof(int64_t));
    assert(D->table != NULL);
    D->loadFactor = 0.0;

    // initialize data array
    D->dataSize = DataInitialSize; 
    D->data = calloc(D->dataSize, sizeof(Element));
    assert(D->data != NULL); 

    // initialize others 
    D->nextIndex = 1;
    D->numPairs = 0;
    D->numDeleted = 0;
    D->density = 1.0;

    return D;
}

// freeDictionary()
// Frees heap memory associated with *pD, and sets *pD to NULL.
void freeDictionary(Dictionary* pD){
    if (pD == NULL || *pD == NULL) return; // check if dictionary is NULL
    Dictionary D = *pD;

    for (uint64_t i = 1; i < D->nextIndex; i++){ // free Elements in Data array 
        if (D->data[i] != NULL)
        freeElement(&D->data[i]);
    }
    
    // free table array and data array 
    free(D->table);
    free(D->data);

    // free dictionary 
    free(D); 
    *pD = NULL; 

}

// Access functions -----------------------------------------------------------

// size()
// Returns the number of key-value pairs in D.
int size(Dictionary D){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: size(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }
    return D->numPairs;
}

// contains()
// Returns true if D contains a pair with key k, returns false otherwise.
bool contains(Dictionary D, keyType k){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: contains(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }

    codeType code = hash(k);

    uint64_t slot = findSlot(D, k, code);
    int64_t index = D->table[slot];

   


    return (index != TableEmpty && 
         index != TableDeleted && strcmp(D->data[index]->key, k) == 0);
}

// getValue()
// Returns the value associated with key k.
// pre: contains(D, k)
valType getValue(Dictionary D, keyType k){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: getValue(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }

    codeType code = hash(k);

    uint64_t slot = findSlot(D, k, code);
    int64_t index = D->table[slot];

    
    if (index != TableDeleted && 
        index != TableEmpty   &&
        strcmp(D->data[index]->key, k) == 0){
        return D->data[index]->val; 
    }
    
    fprintf(stderr, "Dictionary Error: getValue(): key not found");
    exit(EXIT_FAILURE);
}


// Manipulation procedures ----------------------------------------------------

// clear()
// Sets D to the empty state.
void clear(Dictionary D){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: clear(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }

    // free elements in data array 
    for (uint64_t i = 1; i < D->nextIndex; i++){ // free Elements in Data array 
        freeElement(&D->data[i]);
        D->data[i] = NULL; 
    }

    // reset table array entries to empty
    for (size_t i = 0; i < D->tableSize; i++){
        D->table[i] = TableEmpty; 
    }

    // reset other 
    D->nextIndex = 1;
    D->numPairs = 0;
    D->numDeleted = 0;
    D->density = 1.0; 
    D->loadFactor = 0.0;

}

// setValue()
// If D contains a pair with key==k, overwrites the associated value with v,
// otherwise inserts the new pair (k, v) into D.
void setValue(Dictionary D, keyType k, valType v){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: setValue(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }

    // overwrite if D contains k
    if (contains(D, k)){
        for (uint64_t i = 1; i < D->nextIndex; i++){
            if (D->data[i] != NULL && D->data[i]->key != NULL){
                if (strcmp(D->data[i]->key, k) == 0){
                    D->data[i]->val = v;
                    return;
                } 
            }
        }
    }

    // expand data array if full
    if (D->nextIndex >= D->dataSize){
        //fprintf(stdout, "called expand");
        expandData(D);
    }

    // create new element
    Element E = newElement(k, v);
    D->data[D->nextIndex] = E; 

    // insert into table
    insertIndex(D->table, D->tableSize, D->nextIndex, E->code); 

    // update other
    D->numPairs++; 
    D->nextIndex++; 
    D->loadFactor = (double)D->numPairs / D->tableSize; 
    D->density = (double)D->numPairs / (D->numPairs + D->numDeleted);

    // expand table if needed 
    if (D->loadFactor > TableLoadFactorThreshold){
        expandTable(D); 
    }
    
    return; 
}

// removeKey()
// Deletes the pair with key==k from D.
// pre: contains(D, k)
void removeKey(Dictionary D, keyType k){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: removeKey(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }
    if (!contains(D, k)){
        fprintf(stderr, "Dictionary Error: removeKey(): D does not contain specified key\n");
        exit(EXIT_FAILURE);
    }

    uint64_t slot = findSlot(D, k, hash(k));
    int64_t index = D->table[slot]; 
    D->table[slot] = TableDeleted;

    // if (D->data[index]->key != NULL && D->data[index]->key != DataDeleted){
    //    free((char*)D->data[index]->key); 
    // }
    
    D->data[index]->key = DataDeleted;

    D->numPairs--;
    D->numDeleted++;
    D->density = (double)D->numPairs / (D->numPairs + D->numDeleted);
}


// Other operations -----------------------------------------------------------

// copy()
// Returns a new Dictionary containing the same key-value pairs as D.
Dictionary copy(Dictionary D){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: copy(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }

    Dictionary C = newDictionary();

    for (uint64_t i = 1; i < D->nextIndex; i++){ // iterate through D and copy valid pairs
        Element E = D->data[i];
        if (E != NULL && E->key != NULL && E->key != DataDeleted){
            setValue(C, E->key, E->val);
        }
    }
    
    return C; 
}

// equals()
// Returns true if A and B contain the same key-value pairs, and returns false
// otherwise.
bool equals(Dictionary A, Dictionary B){
    if (A == NULL || B == NULL){
        fprintf(stderr, "Dictionary Error: equals(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }
    // check table sizes 
    if (size(A) != size(B)) return false; 

    for (uint64_t i = 1; i < A->nextIndex; i++){ // iterate through A and check if B has matching pair 
        Element E = A->data[i];
        if (E != NULL && E->key != NULL && E->key != DataDeleted){
            if (!contains(B, E->key)) return false;
            if (getValue(B, E->key) != E->val) return false; 
        }
    }
    return true; 
}

// printDictionary()
// Prints a string representation of Dictionary D to the FILE pointer out.
// Each key-value pair is printed on its own line in the form "key : value".
// Pairs will appear in the order in which they were inserted into the Dictionary.
void printDictionary(FILE* out, Dictionary D){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: printDictionary(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }

    for (uint64_t i = 1; i < D->nextIndex; i++){ // iterate through D and print key value pairs 
        Element E = D->data[i];
        if (E != NULL && E->key != NULL && E->key != DataDeleted){
            fprintf(out, "%s : %d\n", E->key, E->val);
        }
    }

}

// printDiagnostic()
// Prints a string representation of the internal state of Dictionary D to FILE out.
// First D->data is printed with accompanying parameters, then D->table
// is printed with its accompanying parameters.
void printDiagnostic(FILE* out, Dictionary D){
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: printDiagnostic(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }
    // print dictionary with parameters
    fprintf(out, "\nData:\n");
    
    if (D == NULL){
        fprintf(stderr, "Dictionary Error: printDictionary(): NULL Dictionary reference\n");
        exit(EXIT_FAILURE);
    }

    for (uint64_t i = 0; i < D->dataSize; i++){ // iterate through D and print key value pairs 
        Element E = D->data[i];
        //if (E != NULL){
            if (E == NULL) {
                fprintf(out, "(null) : 0 : 0\n");
            }
            else if (E->key == DataDeleted){
                fprintf(out, "ÿ : %d : %" PRIu64 "\n", E->val, E->code);
            }
            
            else fprintf(out, "%s : %d :  %" PRIu64 "\n", E->key, E->val, E->code);
        //}
    }

    fprintf(out, "numPairs: %"  PRIu64 "\n", D->numPairs);
    fprintf(out, "numDeleted: %"  PRIu64 "\n", D->numDeleted);
    fprintf(out, "dataSize: %"  PRIu64 "\n", D->dataSize);
    fprintf(out, "nextIndex: %"  PRIu64 "\n", D->nextIndex);
    fprintf(out, "density: %f\n", D->density);
    fprintf(out, "\n"); 

    // print table contents with parameters 
    fprintf(out, "Table\n");
    for (uint64_t i = 0; i < D->tableSize; i++){ \
        if (D->table[i] == TableDeleted) fprintf(out, "%ld : %d\n", i, -1);
        else fprintf(out, "%ld : %" PRIu64 "\n", i, D->table[i]);
    }

    fprintf(out, "\ntableSize: %zu\n", D->tableSize);
    fprintf(out, "loadFactor: %f\n", D->loadFactor);

}




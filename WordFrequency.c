//-----------------------------------------------------------------------------
// Hans Chalmers
// hchalmer
// 2026 Winter CSE101 PA5
// WordFrequency.c
// Parses and reads words from input file and inputs into dictionary 
// for # of apearences
//-----------------------------------------------------------------------------

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include "Dictionary.h"

// findWord()
// Returns true if char array buf contains word, false otherwise. Array buf 
// must consist of consecutive strings separated by the null '\0' character.
bool find(char* token, char** tokens, int n){
    for (int i = 0; i < n; i++){
      if (strcmp(token, tokens[i]) == 0){
         return true;
      }
   }
   return false;
}

// lower()
// Converts all chars in word to lower case.
void lower(char* word){
   int i;
   for ( i=0; word[i] != '\0'; i++) {
      word[i] = tolower( (unsigned char)word[i] );
   }
}

int main(int argc, char * argv[]){

	FILE *infile, *outfile;

    const size_t lineBufferSize = 500000;
    //const size_t tokenBufferSizeIncrement = 1000;
    char lineBuffer[lineBufferSize];
    char* token;                       // a single token in tokens
    char** tokens;                 // string array for all tokens
    size_t tokensSize;            // current physical size of tokenBuffer
    //int tokensNext;               // index of next open element in tokenBuffer
    int tokenCount;
    //int i;
    char delim[] = " \t\n\r\\\"\',<.>/?;:[{]}|`~!@#$%^&*()-_=+0123456789";


    // check command line for correct number of arguments
    if( argc != 3 ){
        fprintf(stderr, "Usage: %s <input file> <output file>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // open files for reading and writing 
    infile  = fopen(argv[1], "r");
    outfile = fopen(argv[2], "w");
    if( infile==NULL ){
        fprintf(stderr, "Unable to open file %s for reading\n", argv[1]);
        exit(EXIT_FAILURE);
    }
    if( outfile==NULL ){
        fprintf(stderr, "Unable to open file %s for writing\n", argv[2]);
        exit(EXIT_FAILURE);
    }

    // read each line of infile, parse tokens, add unique tokens to tokens
    tokenCount = 0;
    tokensSize = 100;
    tokens = malloc(tokensSize * sizeof(char*));
    if( tokens == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }

    while( fgets(lineBuffer, lineBufferSize, infile) != NULL ) {

        // get first token in lineBuffer
        token = strtok(lineBuffer, delim);

        while( token!=NULL ){ // a token exists
            
            // check if new
            lower(token);  // don't distinguish upper and lower case
            // if( find(token, tokens, tokenCount) ){  // already have it
            // token = strtok(NULL, delim);              //    try another
            // continue;
            // }

            // expand tokens if necessary
            if( tokenCount == tokensSize ){  // #bytes needed > #bytes available
            tokensSize *= 2;
            char** temp = realloc(tokens, tokensSize * sizeof(char*));
            if (temp == NULL){
                fprintf(stderr, "Out of memory\n");
                exit(EXIT_FAILURE);
            }
            tokens = temp;
            
            }

            // append token to tokenBuffer
            tokens[tokenCount] = malloc(strlen(token) + 1);
            if (tokens[tokenCount] == NULL){
            fprintf(stderr, "Out of memory\n");
            exit(EXIT_FAILURE);
            }
            strcpy(tokens[tokenCount], token);
            tokenCount++;

            // get next token in lineBuffer
            token = strtok(NULL, delim);        
        }
    }

    // --------------------------------------------------------------------------------------------------
    
	// add words from tokens to dictionary
	Dictionary A = newDictionary(); 
    for( int i = 0; i < tokenCount; i++){
        //fprintf(stdout, "%s\n", tokens[i]);
		//fprintf(stdout, "%d\n", contains(A, tokens[i])); 
        if (!contains(A, tokens[i])) setValue(A, tokens[i], 1); 
		else setValue(A, tokens[i], getValue(A, tokens[i]) + 1); 
    }

	fprintf(outfile, "\n");
	printDictionary(outfile, A);

    // free memory
    for (int i = 0; i < tokenCount; i++){
        free(tokens[i]);
    }
    free(tokens);
	freeDictionary(&A);

    // -----------------------------------------------------------------------------------------------------
    // close files 
    fclose(infile);
    fclose(outfile);

    return(0);
}

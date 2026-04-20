//-----------------------------------------------------------------------------
// DictionaryClient.c
// Test client for the Dictionary ADT
//-----------------------------------------------------------------------------

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "Dictionary.h"

#define MAX_LEN 180

int main(int argc, char* argv[]){

    Dictionary A = newDictionary();
    //int  value[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 
    //               19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29};
    char* word[] = {"one","two","three","four","five","six","seven","eight",
                    "nine","ten","ten","twelve","thirteen","fourteen",
                    "fifteen","sixteen","seventeen","eighteen","nineteen",
                    "twenty","twenty-one","twenty-two","twenty-three","twenty-four",
                    "twenty-five","twenty-six","twenty-seven","twenty-eight",
                    "twenty-nine"};

    
    printDiagnostic(stdout, A);
    // if slot is empty insert 1, else increment
    for( int i = 0; i < 15; i++){
        //fprintf(stdout, "%s\n", tokens[i]);
		//fprintf(stdout, "%d\n", contains(A, tokens[i])); 
        if (!contains(A, word[i])) setValue(A, word[i], 1); 
		else setValue(A, word[i], getValue(A, word[i]) + 1); 
    }

    //printDictionary(stdout, A);
    //printDictionary(stdout, A);
    //clear(A);
    printDiagnostic(stdout, A);
    //fprintf(stdout, "contains 'ten' %d\n", contains(A,"ten"));
    removeKey(A, "one");
    //clear(A);
    printDiagnostic(stdout, A);


    freeDictionary(&A);

    return(EXIT_SUCCESS);
}
# PA1: Streaming Text Search

## Overview
Build text search program with C language.

## Grade
77.5/100

## Objective
- Implement a text search program. Develop C program that can read a large file (can be tens of GB) and perform search functions based on user input.
- Search Functions:
    - Search for single word
    - Search for lines containing all multiple words
    - Search for consecutive words that are wrapped in double quotation marks 
    - Search for lines using simple regular expressions with an asterisk sign (*) wildcard.


## Tasks
  - **Single word search**
    - Search for all occurrences of the word in a given file.
    - **Input format:** a single word
    - **Output format:** `[line number]:[start index of the word]`
  - **Multiple words search**
    - Search for lines containing all the words. Word order does not matter for the line.
    - **Input format:** multiple words separated with a single space and no quotation marks
    - **Output format:** `[line number]`
  - **Consecutive words search**
    - Search the lines containing the whole phrase.
    - **Input format:** multiple words that are wrapped in double quotation marks
        - no spaces exists between `“` and `[word1]`, or `[wordN]` and `”`.
        - Continuous spaces or tabs may exist.
    - **Output format:** `[line number]:[start index of the phrase]`
  - **Wildcard Search**
    - Search for the lines containing at least one occurrence of at least one word 
    being in between word1 and word2.
    - **Input format:** asterisk sign (*) is between two words. `[word1]*[word2]`
        - Only two words could be inputted.
        - no spaces exists between `[word1]` and `*`, or `*` and `word2`.
    - **Output format:** `[line number]`
  - **Exit**
    - Exit the program when input keyword is `PA1EXIT`.
## Score Policy
- Scoring is carried out according to whether each test case passed or not. There is no partial credit for each test case.
- If code takes more than 5 minutes to complete each test case, the score for that test case is not provided.
- The memory of the scoring server is assumed to be 1 GB.

## Restriction
- Use only these listed header files: `unistd.h`, `fcntl.h`, `stdlib.h`, `sys/types.h`, `sys/stat.h`, `errno.h`.
- The name of the binary executable file created through Makefile is set to `pa1`.

## Example Usage
```bash
$ ./pa1 input.txt
loved 
106:30 1122:9 1150:24 3961:25 4739:17 5921:28 
he is 
50 1039 1822 1955 2256 2315 3494 3503 4353 4360 4445 4831 5101 5885 6325 
"he is" 
1955:33 2315:42 5885:22 
he*is 
2315 4445 5101 
PA1EXIT
```
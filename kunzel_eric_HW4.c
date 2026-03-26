/**************************************************************
* Class:  CSC-415-02 Summer 2020
* Name: Eric Kunzel
* Student ID: 917054221
* Project: Assignment 4 – Word Blast
*
* File: kunzel_eric_HW4.txt
*
* Description: This is a program that counts all instances in a text file of a word using threads. The threads should make the procedure faster due to utilization of multiple cores in cpu.
**************************************************************/
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include <ctype.h>
#define WORDSZ_MINIMUM 6

pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;	//initialized mutex lock for use in thread

// You may find this Useful
char * delim = "\"\'.“”‘’?:;-,—*($%)! \t\n\x0A\r";	//used to help remove non letter chars

struct entry
{
	char* word;					//word that is stored
	int occ;					//occurences of word in text
}entry;

struct entry *sortedEntries;				//struct array of entries holds entries alloc in main

int counter = 0;					//counts how many entries are in sortedEntries[]

struct arg_struct					//data
{
	int numThreads;					//number of threads specified by user
	char* filename;					//holds filename to open in threads
	int fd;						//holds unique file descriptors for threads
	int part;					//size of partition in bytes
	int size;					//holds size of file in bytes
	int threadI;					//thread index
	int offset;					//how far to lseek in thread
};

int compareOcc(const void* p1, const void* p2)//compare function for qsort, compares occurences in struct entry
{
	if(((struct entry*)p1)->occ > ((struct entry*)p2)->occ) return -1;
	if(((struct entry*)p1)->occ == ((struct entry*)p2)->occ) return 0;
	return 1;
}

int findWord(char * word)	//returns -1 if parse not in sortedEntries or index of found entry
{
	int index = -1;		//initialized to negative one, changed if word is found in sorted entries
	int str;

	for(int i = 0; i < counter; i++)	//counter not incremented in here
	{
		str = strcmp(sortedEntries[i].word, word);
		if(str == 0)
		{	
			return i;		//index of word that had been counted
		}	
	}
	return index;
}

void addWord(char* parse)		//adds word to array if not there, increments if there
{
	char* string = parse;
	for(int i = 0; string[i]; i++){		//converts all chars to lower case
  		string[i] = tolower(string[i]);
	}
	int index = findWord(string);	//findword returns index of word storage goes counter-1
	if(index == -1)			//if the word hasnt been entered into array yet, new instance
	{	
		pthread_mutex_lock(&mutex1);
		sortedEntries[counter].word = malloc(strlen(string)+1);		//must be freed
		strcpy(sortedEntries[counter].word, string); 			// copies to word in array
		sortedEntries[counter].occ = 1;					//initializes occurence var
		counter++;							//adds to entry counter
		pthread_mutex_unlock(&mutex1);
	}else{						//if word has already been added to array
		pthread_mutex_lock(&mutex1);
		sortedEntries[index].occ++;		//++occurences
		pthread_mutex_unlock(&mutex1);
	}	
}

void* countWords(void* arg)					//counts and ranks 6 or more letters long
{		
	struct arg_struct *args = (struct arg_struct*) arg;
	char* buffer = malloc(args->part);			//allocated buffer memory
	char* ptr = buffer;
	char* parse;
	int ln = 0;						//holds string length to see if 6 or more chars
	args->fd = open(args->filename, O_RDONLY);

	lseek(args->fd, args->offset, SEEK_SET);		//sets file offset for each thread
	read(args->fd, ptr, args->part);			//reads file into buffer ptr
	parse = strtok_r(ptr, delim, &ptr);			//first parse to get past truncated 1st word

	while(parse != NULL)					//cycles through every word in book
	{
		parse = strtok_r(NULL, delim, &ptr);		//strtok_r is thread safe
		if(parse != NULL)
		{
			ln = strlen(parse);	//sets length counter to size of passed in string
		}else{
			ln = 0;		//default
		}
		if(ln >= WORDSZ_MINIMUM)
		{
			addWord(parse);	//calls add if word is big enough
		}
	}

	free(buffer);
	pthread_exit(0);
}

int main (int argc, char *argv[])
{
    //***TO DO***  Look at arguments, open file, divide by threads
    //             Allocate and Initialize and storage structures

    //**************************************************************
    // DO NOT CHANGE THIS BLOCK
    //Time stamp start

	struct stat st;				//stat structure contains info about file
	struct arg_struct args;			//will hold global data for threads
	sortedEntries = (struct entry*) malloc(14000*sizeof(entry));//allocation of array for sorted entries
	args.numThreads = atoi(argv[2]);	//sets numthreads to user specified number of threads
	args.fd = open(argv[1], O_RDONLY);	//opens file assigns file descriptor
	args.filename = argv[1];		//sets filename in arg_struct
	fstat(args.fd,&st);			//fills stat struct with info about file
	args.size = st.st_size;			//st_size returns size of file in bytes
	args.part = args.size/args.numThreads;	//size of partition determiend by dividing size/numThreads
	struct arg_struct array[args.numThreads];//holds unique structs to pass into threads
	for(int i = 0; i < args.numThreads; i++)//populates array
	{
		array[i] = args;
		array[i].threadI = i+1;
		array[i].offset = i * args.part;
	}
	
    struct timespec startTime;
    struct timespec endTime;

    clock_gettime(CLOCK_REALTIME, &startTime);
    //**************************************************************
    // *** TO DO ***  start your thread processing
    //                wait for the threads to finish

	pthread_t tids[args.numThreads];

	for (int i = 0; i<args.numThreads; i++)	//creates unique threads
	{	
		pthread_attr_t attr;
		pthread_attr_init(&attr);
		pthread_create(&tids[i], &attr, countWords , &array[i]);
	}
	for(int i = 0; i<args.numThreads; i++)	//will wait for each thread to finish
	{
		pthread_join(tids[i], NULL);
	}

    // ***TO DO *** Process TOP 10 and display
	
	qsort(sortedEntries, counter, sizeof(entry), compareOcc);	//sorts array

	for(int i = 0; i < 10; i++)		//prints top 10
	{
		printf("# %d ", i+1);
		printf("Word: %s  # of occurences: %d\n", sortedEntries[i].word,sortedEntries[i].occ);
	}

    //**************************************************************
    // DO NOT CHANGE THIS BLOCK
    //Clock output
    clock_gettime(CLOCK_REALTIME, &endTime);
    time_t sec = endTime.tv_sec - startTime.tv_sec;
    long n_sec = endTime.tv_nsec - startTime.tv_nsec;
    if (endTime.tv_nsec < startTime.tv_nsec)
        {
        --sec;
        n_sec = n_sec + 1000000000L;
        }

    printf("Total Time was %ld.%09ld seconds\n", sec, n_sec);
    //**************************************************************


    // ***TO DO *** cleanup

	close(args.fd);	//close loops deallocates memory
	for(int i = 0; i < args.numThreads; i++)
	{
		close(array[i].fd);
	}
	for(int i = 0; i <counter; i++)
	{
		free(sortedEntries[i].word);
	}
	free(sortedEntries);
}

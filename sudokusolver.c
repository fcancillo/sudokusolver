/*sudoku.c
* It solves the provided Sudoku puzzle using a heuristic method, and prints solutions found.
* The user can specify the maximum number of solutions to find, if they exist. 
* The user can request a verbose mode to print, step by step, the cell options it tries until a solution is found.
* The sudoku to solve is read from the standard input, and solutions send to the standard output.
* The algorithm is recursive, and recursivity level depends on the number of empty cells in the initial seed.
* Note that being recursive, processing data are stored in the program memory stack, which increase with each recursive call.
* Therefore, depending on the available memory and the empty cells, the program could generate an exception and abort its execution.
*/
const char* usage = {
	"usage: sudoku [-h][-s number][-v]\n"
	"Solve the sudoku from an initial seed given in the standard input, sending results to the standard output.\n"
	"Note that standard input and output can be redirected from or to a file using the < and > in the command line, as usual.\n"
	"Options are:\n"
	"- h: print this help\n"
	"- v: be verbose printing intermediate data. Default is not verbose, printing only results\n"
	"- s number: number of solutions to find. Default is 1\n"
	"Input should provide data with the initial seed for the nine cells in each row of the nine sudoku rows.\n"
	"This initial data for each cell shall be a digit, with the number for the cell, or a _ (underscore) or * (asterisc) when it is empty.\n"
	"Any other character is ignored.\n"
	"Input example of initial seed in readable format tipically placed in a text file to be redirected to the standard input:\n"
	"5 3 _ | _ 7 _ | _ _ _\n"
	"6 _ _ | 1 9 5 | _ _ _\n"
	"_ 9 8 | _ _ _ | _ 6 _\n"
	"---------------------\n"
	"8 _ _ | _ 6 _ | _ _ 3\n"
	"_ _ _ | 8 _ 3 | _ _ 1\n"
	"7 _ _ | _ 2 _ | _ _ 6\n"
	"---------------------\n"
	"_ 6 _ | _ _ _ | 2 8 _\n"
	"_ _ _ | 4 1 9 | _ _ 5\n"
	"_ _ _ | _ 8 _ | _ 7 9\n"
};
const char* unkOptMsg = "Unknown option %s\n";
const char* solsToFindMsg = "Solutions to find: %d\n";
const char* initialSeedMsg = "Sudoku to solve:\n";
const char* noComplianceMsg = "Value in row %d colum %d does not satisfy the rules of Sudoku\n";
const char* noDataMsg = "Empty seed\n";
const char* solutionTitle = "Solution %d (%d):\n";
const char* noSolutionMsg = "This option and its derivatives are not a solution due to the cell in row=%d column=%d content\n";
const char* optionMsg = "Checking value %d for cell in row %d, column %d:\n";
const char* optsTitle = "Options:\n";
const char* cpuTimeMsg = "The CPU execution lasted %d clock ticks, or %f sec.\n";

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LIN 9
#define COL 9
#define MAXDIGITS 9
#define NOPTIONS 10
#define TRUE 1
#define FALSE 0
/*
 *globals
 */
int recLevel = 0;		/*current recurrence level*/
int ierr, jerr, valerr;	/*if error, cell indexes and value*/
int numSol = 1;			/*number of solutions to find (if they exist)*/
int currSol = 0;		/*number of the current solution*/
int beVerbose = FALSE;

/*
 *readSudoku
 * reads from the standard input an initial seed for a Sudoku to be solved.
 * To store and process sudoku data, internally each sudoku cell containts a bit pattern of nine bits,
 * with one bit corresponding to each possible digit. When a bit is set to 1, the corresponding digit is in the cell.
 * A cell can be empty (all bits set to 0), can contain one digit (for example 000010000 if contains digit 5), or contain
 * several digits (for example 000000011 means that cell contains digits 1 and 2, 100001100 digits 9, 4 and 3. etc.).
 * The inial seed can contain only cells with one digit or empty cells.
 * During the process to compute a solution a cell can contain several digits, which are options to be analysed.
 * 
 * @argument sudoku: is the two dimensions array to place the data read
 * @return 0 if no data read from input, <> 0 otherwise
 */
int readSudoku(int sudoku[LIN][COL]) {
	int i, j, c;

	memset(sudoku, 0, sizeof(sudoku));
	i = j = 0;
	while ((c = getchar()) != EOF) {
		switch (c) {
			case '1': sudoku[i][j] = 0001; break;
			case '2': sudoku[i][j] = 0002; break;
			case '3': sudoku[i][j] = 0004; break;
			case '4': sudoku[i][j] = 0010; break;
			case '5': sudoku[i][j] = 0020; break;
			case '6': sudoku[i][j] = 0040; break;
			case '7': sudoku[i][j] = 0100; break;
			case '8': sudoku[i][j] = 0200; break;
			case '9': sudoku[i][j] = 0400; break;
			case '*':
			case '_': sudoku[i][j] = 0000; break;
			default: continue;
		}
		if (++j >= COL) {
			if (++i >= LIN) break;
			j = 0;
		}
	}
	return i + j;
}
/*
 *printFlag
 * prints line flag according to the current recurrence level
 * 
 * @argument stepMode: when not 0 (TRUE) flag is printed
 */
void printFlag(const int stepMode) {
	if (stepMode) printf("%2d>", recLevel);
}
/*printCell
 * prints the given cell content according the given mode
 * 
 *@argument cell: with the cell value to print
 *@argument stepMode: when not 0 (TRUE) the options format is used, else it is used the solution format.
*/
void printCell(int cell, const int stepMode)
{
	if (cell == 0) {
		if (stepMode) puts(".........:");
		else printf("  ");
		return;
	}
	int digit = '1';
	for (int k = 0; k < MAXDIGITS; k++) {
		if ((cell & 1) == 1) putc(digit, stdout);
		else if (stepMode) putc('.', stdout);
		cell >>= 1;
		digit++;
	}
	if (stepMode) putc(':', stdout);
	else putc(' ', stdout);
}
/*printSep
 * prints a separating line
 * 
 *@argument stepMode: when not 0 (TRUE) the options format is used, else it is used the solution format.
*/
void printSep(const int stepMode) {
	int lineLen = 22;			//default, = 9 cells x 2 chars + 4 separators
	if (stepMode) lineLen = 95; // = 9 cells x 10 chars + 4 separators
	printFlag(stepMode);
	for (int i=0; i< lineLen; i++) putc('-', stdout);
	putc('\n', stdout);
}
/*
 *printStep
 * prints the given sudoku using a format depending on the mode.
 * The format should contain two %d: fist would be the current solution number and second the total number of solutions to find.
 * 
 *@argument title: with a title format for the sudoku.
 *@argument sudoku: the sudoku array to print
 *@argument stepMode: when not 0 (TRUE) the options format is used, else it is used the solution format.
*/
void printStep(const char* title, int sudoku[LIN][COL], const int stepMode) {
	printFlag(stepMode);
	printf(title, currSol, numSol);
	for (int i = 0; i < LIN; i++) {
		if ((i % 3) == 0) {
			printSep(stepMode);
		}
		printFlag(stepMode);
		for (int j = 0; j < COL; j++) {
			if ((j % 3) == 0) putc('|', stdout);
			printCell(sudoku[i][j], stepMode);
		}
		puts("|");
	}
	printSep(stepMode);
}
/*
 *digitsCell
 * counts the number of digits (options) in the given cell
 * 
 * @argument cell: the cell value
 * @return the number of digits in the cell
 */
int digitsCell(int cell) {
	int digits = 0;

	while (cell != 0) {
		digits += cell & 01;
		cell >>= 1;
	}
	return (digits);
}
/*checkCompliance
 * cheks if all cells having only one digit satisfy sudoku rules.
 * 
 * @argument sudoku: is the sudoku to check
 * @return TRUE if it is compliant, FALSE otherwise
 */
int checkCompliance(int sudoku[LIN][COL]) {
	int i, j, k, l, ijcell;

	for (i = 0; i < LIN; i++)
		for (j = 0; j < COL; j++) {
			ijcell = sudoku[i][j];
			if (digitsCell(ijcell) == 1) {
				ierr = i + 1; jerr = j + 1;
				for (k = 0; k < LIN; k++) if ((k != i) && (ijcell == sudoku[k][j])) return FALSE; //not unique in the column
				for (k = 0; k < COL; k++) if ((k != j) && (ijcell == sudoku[i][k])) return FALSE; //not unique in the row
				for (k = (i / 3) * 3; k < (i / 3) * 3 + 3; k++)
					for (l = (j / 3) * 3; l < (j / 3) * 3 + 3; l++)
						if ((ijcell == sudoku[k][l]) && ((k != i) || (l != j))) return FALSE; //not unique in the subtable
			}
		}
	return TRUE;
}
/*isSolution
 * checks if the given sudoku is a solution: each cell has one digit satisfying Sudoku rules.
 * 
 * @argument sudoku: is the sudoku to check
 * @return TRUE if it is a solution, FALSE otherwise
 */
int isSolution(int sudoku[LIN][COL]) {
	for (int i = 0; i < LIN; i++)
		for (int j = 0; j < COL; j++)
			if (digitsCell(sudoku[i][j]) != 1) return (FALSE);
	return (checkCompliance(sudoku));
}
/*setOptions
 * computes a new sudoku setting options in empty cells of the given sudoku or copying to it non-empty cells.
 * Note that being cells bit patterns of digits, the options for a given empty cell in an input sudoku is the binary NOT
 * of the binary OR of the contents of all cells in the same row, same column and same submatrix of the sudoku.
 * The value returns can be:
 * 0, if after setting options, at least one cell remains empty
 * 1, if after setting options all cells with options have only one digit
 * NOPTIONS, if after trying to set options, no cell with options has been set
 * 
 * @argement outSdk: the output sudoku where the options would be generated
 * @argument inSdk: the input sudoku
 * @return the minimun number of digits in any cell set with options or NOPTIONS if no cells with options have been set
 */
int setOptions(int outSdk[LIN][COL], const int inSdk[LIN][COL]) {
	int SumLin[LIN] = { 0 };
	int SumCol[COL] = { 0 };
	int SumCel[LIN / 3][COL / 3] = { 0 };
	int minOptions = NOPTIONS;
	for (int i = 0; i < LIN; i++)
		for (int j = 0; j < COL; j++) SumLin[i] |= inSdk[i][j];
	for (int j = 0; j < COL; j++)
		for (int i = 0; i < LIN; i++) SumCol[j] |= inSdk[i][j];
	for (int i = 0; i < LIN; i++)
		for (int j = 0; j < COL; j++) SumCel[i / 3][j / 3] |= inSdk[i][j];
	for (int i = 0; i < LIN; i++)
		for (int j = 0; j < COL; j++)
			if (inSdk[i][j] != 0) outSdk[i][j] = inSdk[i][j];	//keeps the value of nonempty cell
			else {	//set the options for the empty cell
				outSdk[i][j] = 0777 & ~(SumLin[i] | SumCol[j] | SumCel[i / 3][j / 3]);
				if (minOptions > digitsCell(outSdk[i][j])) minOptions = digitsCell(outSdk[i][j]);
			}
	return (minOptions);
}
/*consolidate
 * consolidates from a sudoku with options the cells with one digit which is compliant to rules, copying them to the solution.
 * 
 * @argument solution: is the sudoku with a solution
 * @argument options: is the sudoku with options
 * @return the number of cells consolidated
 */
int consolidate(int solution[LIN][COL], const int options[LIN][COL]) {
	int consolidatedCells = 0;
	if (checkCompliance(options))
		for (int i = 0; i < LIN; i++)
			for (int j = 0; j < COL; j++)
				if ((solution[i][j] == 0) && (digitsCell(options[i][j]) == 1)) {
					solution[i][j] = options[i][j];
					consolidatedCells++;
				}
	return (consolidatedCells);
}
/*solveSdk
 * solves the given sudoku.
 * 
 * @argument sdk: with the Sudoku to solve
 * @return TRUE if solution found, FALSE otherwise
 */
int solveSdk(int sdk[LIN][COL]) {
	int options[LIN][COL];	//to place options in each cell
	int sudoku[LIN][COL];	//to save a solution
	int i, j, k, opcMask, solFound, numOptions;

	recLevel++;
	solFound = FALSE;
	memcpy(sudoku, sdk, sizeof sudoku);	//needed due to recurrence
	//iterate to fix in the input sudoku the cells having only one option and generate the new options
	do {
		numOptions = setOptions(options, sudoku);
		if (numOptions != 1) break;	//cells have been added with several options and none with one option, or no cells added
		//cells added with only one option: fix them to the solution
	} while (consolidate(sudoku, options));
	if (beVerbose) printStep(optsTitle, options, TRUE);
	switch (numOptions) {
	case 0:		//a cell remains empty after setting options
	case 1:		//all options added have only one digit
	case NOPTIONS:	//no options have been added
		if (isSolution(sudoku)) {
			currSol++;
			printStep(solutionTitle, sudoku, FALSE);
			solFound = TRUE;
		}
		else {
			if (beVerbose) {
				printFlag(TRUE);
				printf(noSolutionMsg, ierr, jerr);
			}
		}
		break;
	default:
		//find the first cell having options
		i = j = 0;
		while (digitsCell(options[i][j]) < 2) {
			j++;
			if (j == COL) { i++; j = 0; }
			if (i == LIN) break;
		}
		//solve the sudoku for each option in this cell
		opcMask = 1;
		for (k = 0; (k < MAXDIGITS) && (currSol < numSol); k++) {
			if ((options[i][j] & opcMask) != 0) {
				sudoku[i][j] = opcMask;
				if (beVerbose) {
					printFlag(TRUE);
					printf(optionMsg, k + 1, i + 1, j + 1);
				}
				solFound = solveSdk(sudoku);
			}
			opcMask <<= 1;
		}
	}
	recLevel--;
	return (solFound);
}

int main(int argc, char* argv[])
{
	clock_t t = clock();
	int sudoku[LIN][COL] = { 0 };
	int n = 1;
	while (n < argc) {	//extract arguments from command line
		if (strcmp(argv[n], "-h") == 0) {
			puts(usage);
			return 0;
		}
		else if (strcmp(argv[n], "-v") == 0) {
			beVerbose = TRUE;
		}
		else if (strcmp(argv[n], "-s") == 0) {
			if (++n < argc) {
				numSol = atoi(argv[n]);
			}
		}
		else {
			printf(unkOptMsg, argv[n]);
			return 1;
		}
		n++;
	}
	printf(solsToFindMsg, numSol);
	readSudoku(sudoku);
	printStep(initialSeedMsg, sudoku, FALSE);
	if (checkCompliance(sudoku)) solveSdk(sudoku);
	else printf(noComplianceMsg, ierr, jerr);
	t = clock() - t;
	printf(cpuTimeMsg, t, (float)(t) / CLOCKS_PER_SEC);
	return 0;
}


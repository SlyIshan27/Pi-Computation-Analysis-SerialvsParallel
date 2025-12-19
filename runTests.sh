#!/bin/bash
# To run do this: ./runTests.sh <program> <input_file> <output_file> <print_flag>
# <program>    : ./serial or ./parallel
# <input_file> : Path to the test input file (In tests folder)
# <output_file>: Path to the file where results will be appended (output folder)
# <print_flag> : true or false (controls printing in parallel version) (for serial version use 1 to print, for A1 use true to print)

#Variables for command line arguments
PROGRAM=$1
INPUT_FILE=$2
OUTPUT_FILE=$3
PRINT_FLAG=$4

if [ -z "$PROGRAM" ] || [ -z "$INPUT_FILE" ] || [ -z "$OUTPUT_FILE" ] || [ -z "$PRINT_FLAG" ]; then
    echo "Usage: $0 <program> <input_file> <output_file> <print_flag>"
    exit 1
fi


echo "Running $PROGRAM on $INPUT_FILE 30 times..."
echo "----------------------------------------" >> "$OUTPUT_FILE"
echo "Test: $INPUT_FILE | Program: $PROGRAM | Date: $(date)" >> "$OUTPUT_FILE"

#Loop to run the program 30 times and append output to the output file
for i in {1..30}
do
    echo "Run #$i" >> "$OUTPUT_FILE"
    $PROGRAM "$INPUT_FILE" "$PRINT_FLAG" >> "$OUTPUT_FILE" 2>&1
    echo "" >> "$OUTPUT_FILE"
done

echo "----------------------------------------" >> "$OUTPUT_FILE"
echo "All runs completed and appended to $OUTPUT_FILE"

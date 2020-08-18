#if 0
#include <stdio.h>
#include <vector>
#include <string>
#include "csvparser.h"
#include <stdio.h>
#include <iostream>

using namespace std;
std::vector<string> ReadCsvFile(string &path) {
    std::vector<string> vctResult;
    CsvParser *csvparser = CsvParser_new(path.c_str(), ",", 1);
    const CsvRow *header = CsvParser_getHeader(csvparser);

    if (header == NULL) {
        cout<<"error:"<<CsvParser_getErrorMessage(csvparser)<<endl;
        return vctResult;
    }
    const char **headerFields = CsvParser_getFields(header);
    CsvRow *row;
    while ((row = CsvParser_getRow(csvparser)) ) {
        const char **rowFields = CsvParser_getFields(row);
        string rowStr = "";
        for (int i = 0 ; i < CsvParser_getNumFields(row) ; i++) {
            rowStr += ",";
            rowStr += rowFields[i];
        }
        vctResult.push_back(rowStr);
        cout<<"line:"<<rowStr<<endl;
        CsvParser_destroy_row(row);
    }
    CsvParser_destroy(csvparser);
    return vctResult;
}

int main() {
    string path = "example_file_with_header.csv";
    std::vector<string> vctResult = ReadCsvFile(path);
	
    return 0;
}

#endif
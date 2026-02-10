#include <iostream>
#include <fstream>
#include <cstring>
#include <cctype>
#include <vector>
#include <stdlib.h>

using namespace std;

ifstream f("python_code.txt");
ofstream g("cpp_code.txt");

char variables[100][100];
char types[100][100];
int varCount = 0;

///for indentation, to know when to close {}
int currentIndent = 0;
int previousIndent = 0;

///  stack to remember indentations and types for functions
int blockStack[100];
int blockTypeStack[100]; 
int stackTop = -1;

///  block types
const int BLOCK_NORMAL = 0;
const int BLOCK_CLASS = 1;

// remove space 
void remSpace(char* str) {
    if (!str) return;

    // 1. Remove trailing spaces
    int len = strlen(str);
    while (len > 0 && (str[len - 1] == ' ' || str[len - 1] == '\t' || str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[--len] = '\0';
    }
    // 2. Find start of actual content
    char* start = str;
    while (*start == ' ' || *start == '\t') {
        start++;
    }
    // 3. Shift content to the left manually (No memmove)
    if (start != str) {
        int i = 0;
        while (*start) {
            str[i] = *start;
            i++;
            start++;
        }
        str[i] = '\0'; // Ensure the string ends correctly
    }
}

// stack functions
void push(int indent, int type) {
    stackTop++;
    blockStack[stackTop] = indent;
    blockTypeStack[stackTop] = type;
}

int pop(int& type) {
    if (stackTop >= 0) {
        int indent = blockStack[stackTop];
        type = blockTypeStack[stackTop];
        stackTop--;
        return indent;
    }
    return -1;
}

int peek() {
    if (stackTop >= 0) return blockStack[stackTop];
    return -1;
}

bool isEmpty() {
    return stackTop == -1;
}

// check if variable exists
int findVariable(char* name) {
    for (int i = 0; i < varCount; i++) {
        if (strcmp(variables[i], name) == 0) return i;
    }
    return -1;
}
// get variable type
bool getVariableType(char* varName, char* resultType) {
    int k = findVariable(varName);
    if (k != -1) {
        strcpy(resultType, types[k]);
        return true;
    }
    return false;
}

///  determine vector content type (int double string) 
void detVecType(char* listContent, char* resultType) {
    bool hasDouble = false;
    bool hasString = false;
    bool hasChar = false;
    bool hasBool = false;
    bool hasClass = false;

    char buffer[1000];
    strcpy(buffer, listContent);
    // remove []
    if (buffer[0] == '[') {
        int len = strlen(buffer);
        if (buffer[len-1] == ']') buffer[len-1] = '\0';
        memmove(buffer, buffer+1, len); 
    }
    //split by commas the elements and find their types
    char* element = strtok(buffer, ",");
    while (element) {
        remSpace(element);
        if (element[0] == '"')
            hasString = true;
        else if (element[0] == '\'') 
            hasChar = true;
        else if (strcmp(element, "True") == 0 || strcmp(element, "False") == 0) 
            hasBool = true;
        else if (strchr(element, '.')) 
            hasDouble = true;
        else if (isalpha(element[0]) || element[0] == '_') //letters and numbers
            hasClass = true;
        element = strtok(NULL, ",");
    }

    if (hasString || hasBool || hasClass) 
        strcpy(resultType, "vector<string>"); 
    else 
        if (hasChar) 
            strcpy(resultType, "vector<char>");
        else if (hasDouble) 
            strcpy(resultType, "vector<double>");
        else    
            strcpy(resultType, "vector<int>");
}
/// logic to find type of variable based on given value 
void findType(char* value, char* resultType) {
    remSpace(value);
    
    if (value[0] == '[') { 
        detVecType(value, resultType); 
        return; 
    }

    //string
    if (value[0] == '"' || value[0] == '\'') {
        if (strlen(value) == 3 && value[0] == '\'') 
            strcpy(resultType, "char");
        else 
            strcpy(resultType, "string");
        return;
    }

    //bool
    if (strcmp(value, "True") == 0 || strcmp(value, "False") == 0) { 
        strcpy(resultType, "bool"); 
        return;
    }

    //map
    if (value[0] == '{') { 
        strcpy(resultType, "map"); 
        return; 
    }

    bool isVar = true;
    //starts with _or letter to be valid variable
    if (isalpha(value[0]) || value[0] == '_') {
        //check rest of characters not to be invalid
        for (int i = 1; value[i]; i++) {
            if (!isalnum(value[i]) && value[i] != '_') {
                 isVar = false;
                break;
             }
        }
        if (isVar) {
            char varType[50];
            //if its a variable that we have declared, puts its type
            if (getVariableType(value, varType)) { 
                strcpy(resultType, varType); 
                return; 
            }
        }
    }
    //double or int
    bool hasDecimal = false;
    bool isNumber = true;
    for (int i = 0; value[i]; i++) {
        if (value[i] == '.') 
        hasDecimal = true;
        else if ((value[i] < '0' || value[i] > '9') && value[i] != '-') 
            isNumber = false;
    }

    if (isNumber) {
        if (hasDecimal) 
            strcpy(resultType, "double");
        else 
            strcpy(resultType, "int");
        return;
    }
    //functions calls
    strcpy(resultType, "auto");
}

void convertValue(char* pyValue, char* cppValue, char* varType) {
    remSpace(pyValue);
    if (strcmp(pyValue, "True") == 0) { 
        strcpy(cppValue, "true"); 
        return;
    }

    if (strcmp(pyValue, "False") == 0) {
         strcpy(cppValue, "false");
         return;
    }

    if (strcmp(pyValue, "None") == 0) {
         strcpy(cppValue, "0"); 
         return; 
    }
    
    // convert "a" to 'a' if previous type is char
    if (strcmp(varType, "char") == 0 && pyValue[0] == '"') {
        cppValue[0] = '\''; 
        cppValue[1] = pyValue[1];
        cppValue[2] = '\''; 
        cppValue[3] = '\0';
        return;
    }
    
   //  list to vector {a,b}
    if (pyValue[0] == '[') {
        cppValue[0] = '{';
        int i = 1, j = 1;
        
        // copy contents until ']'
        while (pyValue[i] && pyValue[i] != ']') {
            cppValue[j++] = pyValue[i++];
        }
        
        // Close } after the loop finishes
        cppValue[j++] = '}'; 
        cppValue[j] = '\0';
        return;
    }

    strcpy(cppValue, pyValue);
}

void handleVariables(char* line) {
    char varName[100], value[500], varType[50], cppValue[500];
        char* equals = strchr(line, '=');
    if (!equals) 
        return;

    // extracts  variable name from the left side of =
    int j = 0;
    for (char* c = line; c < equals; c++) 
        if (*c != ' ' && *c != '\t') 
            varName[j++] = *c;

    varName[j] = '\0';
    // extracts from the right of = for checking value
    strcpy(value, equals + 1);
    remSpace(value);
    int existingVar = findVariable(varName);
    findType(value, varType);

    //it is a function call, set type to auto
    if (strchr(value, '(') && !strstr(value, "input")) 
        strcpy(varType, "auto");

    // checks if an existing variable its type changed if yes => redeclared and creates a new name 
    bool redeclared = false;
    char finalVarName[120];
    strcpy(finalVarName, varName);

    if (existingVar != -1) {
        if (strcmp(types[existingVar], varType) != 0 && strcmp(varType, "auto") != 0 && 
        strcmp(types[existingVar], "auto") != 0) {
            sprintf(finalVarName, "%s_%d", varName, varCount);
            redeclared = true;
        }
    }

    // if new variable or redeclared - we declare it 
    if (existingVar == -1 || redeclared) {
        strcpy(variables[varCount], finalVarName);
        strcpy(types[varCount], varType);
        varCount++;
        convertValue(value, cppValue, varType);
        g << varType << " " << finalVarName << " = " << cppValue << ";\n";
    } 
    // if old - it is an update to an existing variable, just assign
    else {
        convertValue(value, cppValue, varType);
        g << finalVarName << " = " << cppValue << ";\n";
    }
}

void printingLogic(char* s) {
    char* printing_search = strstr(s, "print");
    // checks for correct parentheses closing
    char* firstBracket = strchr(printing_search, '(');
    char* lastBracket = strrchr(printing_search, ')');
    if (!firstBracket || !lastBracket)
        return;

    // takes the content inside the parentheses
    char content[500];
    int len = 0;
    for (char* c = firstBracket + 1; c < lastBracket; c++) 
        content[len++] = *c;
    content[len] = '\0';
    remSpace(content);

    // check if the content is a known variable (vector/map) to use template print functions
    int varIdx = findVariable(content);
    if (varIdx != -1) {
        if (strncmp(types[varIdx], "vector", 6) == 0) {
            g << "printVector(" << content << ");\n";
            return;
        }
        if (strncmp(types[varIdx], "map", 3) == 0) {
            g << "printMap(" << content << ");\n";
            return;
        }
    }

    // default printing logic using cout for int and strings
    g << "cout << ";
    bool inQuotes = false;
    for (char* c = firstBracket + 1; c < lastBracket; c++) {
        if (*c == '"' || *c == '\'') { 
            inQuotes = !inQuotes;
             g << *c; 
        }
        else if (inQuotes) 
            g << *c;
        else {
            // replace python commas with << separators
            if (*c == ',')
                 g << " << \" \" << ";
            else if (*c != ' ') 
                g << *c;
            // handle cases like print(a+b)
            else if (isalnum(*(c - 1)) && isalnum(*(c + 1)))
                 g << *c;
        }
    }
    g << " << endl;\n";
}

void inputLogic(char* line) {
    char varName[100], inputType[50];   
    // checks if it is an assignment line 
    char* equals = strchr(line, '=');
    // finds variable name from the left side of =
    int j = 0;
    for (char* c = line; c < equals; c++) 
        if (*c != ' ' && *c != '\t') 
            varName[j++] = *c;
    varName[j] = '\0';

    // checks the right side to find input type 
    char* rightSide = equals + 1;
    if (strstr(rightSide, "int(input"))
        strcpy(inputType, "int");
    else if (strstr(rightSide, "float(input")) 
        strcpy(inputType, "double");
    else if (strstr(rightSide, "bool(input")) 
        strcpy(inputType, "bool");
    else 
        strcpy(inputType, "string");

    // if new variable, declare it 
    if (findVariable(varName) == -1) {
        strcpy(variables[varCount], varName);
        strcpy(types[varCount], inputType); 
        varCount++;
        g << inputType << " " << varName << ";\n";
    }

    // read variable
    g << "cin >> " << varName << ";\n";
}

//indentation for closing {}
int getIndentation(char* line) {
    int indent = 0;
    for (int i = 0; line[i] == ' ' || line[i] == '\t'; i++) {
        if (line[i] == ' ') 
            indent++;
        else if (line[i] == '\t') 
            indent += 4;
    }
    return indent;
}

void conditionalLogic(char* line) {
    char* ifPos = strstr(line, "if ");
    char* elifPos = strstr(line, "elif ");
    char* elsePos = strstr(line, "else:");

    //checks for elif
    if (elifPos) {
        char* start = elifPos + 5; 
        char* colon = strchr(start, ':');
        *colon = '\0'; 
        g << "else if (" << start << ") {\n";
    } 
    // checks for if
    else if (ifPos) {
        char* start = ifPos + 3;
        char* colon = strchr(start, ':');
        *colon = '\0'; 
        g << "if (" << start << ") {\n";
    } 
    // checks for else
    else if (elsePos) {
        g << "else {\n";
    }
}

void whileLogic(char* line) {
    char* whilePos = strstr(line, "while ");
    //starts after while
    char* condition = whilePos + 6; 
    char* colon = strchr(condition, ':');
    *colon = '\0';
    g << "while (" << condition << ") {\n";
}

void forLogic(char* line) {
    char* forPos = strstr(line, "for ");
    char* inPos = strstr(line, " in ");
    char* colon = strchr(line, ':');
    char varName[50], rangePart[200];
    int vLen = 0, rLen = 0;
    // extract variable name 
    for (char* c = forPos + 4; c < inPos; c++) 
        if (*c != ' ')
             varName[vLen++] = *c;
    varName[vLen] = '\0';
    // extract range or in list part
    for (char* c = inPos + 4; c < colon; c++) 
        rangePart[rLen++] = *c;
    rangePart[rLen] = '\0';
    if (strstr(rangePart, "range(")) {
        char* p = strchr(rangePart, '(');
        char args[3][50]; 
        int virgule = 0;
        // extract arguments inside range()
        char* condition = p + 1; 
        char buffer[50]; // to hold each argument between ,
        int k = 0;
        //initially for i in range()
        char start[50] = "0", end[50] = "0", step[50] = "1";
        while (*condition && *condition != ')') {
            if (*condition == ',') { 
                buffer[k] = '\0'; 
                remSpace(buffer);
                strcpy(args[virgule++], buffer); 
                k = 0; 
            }
            else 
                buffer[k++] = *condition;
            condition++;
        }
        buffer[k] = '\0'; 
        remSpace(buffer); 
        strcpy(args[virgule++], buffer);
        //for i in range
        if (virgule == 1) 
            strcpy(end, args[0]);
        // for i in range(start, end)
        else if (virgule == 2) { 
            strcpy(start, args[0]); 
            strcpy(end, args[1]);
        }
        // for i in range(start, end, step)
        else if (virgule == 3) { 
            strcpy(start, args[0]); 
            strcpy(end, args[1]); 
            strcpy(step, args[2]); 
        }
        g << "for (int " << varName << " = " << start << "; " << varName << " < " << end << "; " << varName << "+=" << step << ") {\n";
    } 
    else 
    // for i in collection
        g << "for (auto " << varName << " : " << rangePart << ") {\n";
}

void functionLogic(char* line) {
    char* defPos = strstr(line, "def ");
    char* start = defPos + 4; 
    char* paranthesis = strchr(start, '('); 
    char* endParanthesis = strchr(start, ')');
    char funcName[100]; 
    //name of the function
    strncpy(funcName, start, paranthesis - start); 
    funcName[paranthesis - start] = '\0';
    // we use auto for the return type because Python doesn't specify it
    g << "auto " << funcName << "(";
    char params[200];
    int pLen = 0;
    for (char* c = paranthesis + 1; c < endParanthesis; c++) 
        params[pLen++] = *c; 
    params[pLen] = '\0';
    if (pLen > 0) {
        //for variables splitting
        char* element = strtok(params, ","); 
        bool first = true;
        while (element) {
            while (*element == ' ') 
                element++; 
            //writes , only if not the first variable
            if (!first) 
                g << ", ";
                g << "auto " << element;
                first = false;
            element = strtok(NULL, ",");
        }
    }
    g << ") {\n";
}

void returnLogic(char* line) {
    char* returnPos = strstr(line, "return ");
    char val[500]; 
    strcpy(val, returnPos + 7); 
    remSpace(val);
    if (strcmp(val, "True") == 0) 
        g << "return true;\n";
    else if (strcmp(val, "False") == 0) 
        g << "return false;\n";
    else 
        g << "return " << val << ";\n";
}

void classLogic(char* line) {
    char* classPos = strstr(line, "class "); 
    char* colon = strchr(line, ':');
    char name[100]; 
    int n = 0;
    for (char* c = classPos + 6; c < colon; c++) 
        if (*c != ' ' && *c != '(')
             name[n++] = *c; 
        else if (*c == '(') 
            break;
    name[n] = '\0';
    g << "class " << name << " {\npublic:\n";
}

void functionCallLogic(char* line) {
    remSpace(line);
    //from True to true
    for (int i = 0; line[i]; i++) {
        if (strncmp(line + i, "True", 4) == 0 && (i == 0 || !isalnum(line[i - 1]))) { 
            g << "true"; 
            i += 3; 
        }
        else if (strncmp(line + i, "False", 5) == 0 && (i == 0 || !isalnum(line[i - 1]))) {
             g << "false";
            i += 4;
        }
        else 
            g << line[i];
    }
    g << ";\n";
}

void closeBlocks(int indentation) {
    //indentation decreases
    while (!isEmpty() && peek() >= indentation) {
        int type; 
        pop(type);
        if (type == BLOCK_CLASS) 
            g << "};\n"; 
        else 
            g << "}\n";
    }
}

int main() {
    //setups
    g << "#include <iostream>\n";
    g << "#include <string>\n";
    g << "#include <vector>\n";
    g << "#include <map>\n";
    g << "#include <variant>\n";
    g << "using namespace std;\n\n";

    // template function for printing vectors
    g << "template<typename T>\n";
    g << "void printVector(const vector<T>& v) {\n";
    g << "    cout << \"[\";\n";
    g << "    for (int i = 0; i < v.size(); i++) {\n";
    g << "        cout << v[i];\n";
    g << "        if (i < v.size() - 1) cout << \", \";\n";
    g << "    }\n";
    g << "    cout << \"]\" << endl;\n";
    g << "}\n\n";

    // template function for printing maps
    g << "template<typename K, typename V>\n";
    g << "void printMap(const map<K, V>& m) {\n";
    g << "    cout << \"{\";\n";
    g << "    int i = 0;\n";
    g << "    for (auto const& [key, val] : m) {\n";
    g << "        cout << key << \": \" << val;\n";
    g << "        if (i < m.size() - 1) cout << \", \";\n";
    g << "        i++;\n";
    g << "    }\n";
    g << "    cout << \"}\" << endl;\n";
    g << "}\n\n";

    char s[1000]; //line readed
    
    // pass 1- only code in function and class 
    bool isActive = false;
    while (f.getline(s, 1000)) {
        char* cursor = s;
        while (*cursor == ' ' || *cursor == '\t') 
            cursor++;
        //ignore comments
        if (*cursor == '\0' || *cursor == '#') 
            continue;
        currentIndent = getIndentation(s);
        if (currentIndent == 0) {
            closeBlocks(currentIndent);
            bool isDef = (strncmp(cursor, "def ", 4) == 0);
            bool isClass = (strncmp(cursor, "class ", 6) == 0);
            isActive = (isDef || isClass);
        } 
        //skips line
        else {
             if (!isActive) 
                continue; 
             closeBlocks(currentIndent);
        }
        // process only if inside a function or class
        if (isActive) {
            bool isDef = (strncmp(cursor, "def ", 4) == 0);
            bool isClass = (strncmp(cursor, "class ", 6) == 0);
            if (isClass) { 
                classLogic(s); 
                push(currentIndent, BLOCK_CLASS);
            }
            else if (isDef) { 
                functionLogic(s); 
                push(currentIndent, BLOCK_NORMAL); 
            }
            else {
                // other logic inside functions or classes
                if (strncmp(cursor, "return ", 7) == 0) 
                    returnLogic(s);
                else if (strncmp(cursor, "if ", 3) == 0 || strncmp(cursor, "elif ", 5) == 0 || strncmp(cursor, "else:", 5) == 0) {
                     conditionalLogic(s); 
                     push(currentIndent, BLOCK_NORMAL); 
                }
                else if (strncmp(cursor, "for ", 4) == 0) { 
                    forLogic(s); 
                    push(currentIndent, BLOCK_NORMAL); 
                }
                else if (strncmp(cursor, "while ", 6) == 0) { 
                    whileLogic(s); 
                    push(currentIndent, BLOCK_NORMAL); 
                }
                else if (strstr(cursor, "print(")) 
                    printingLogic(s);
                else if (strchr(cursor, '=') && !strstr(cursor, "==")) 
                    handleVariables(s);
            }
        }
        previousIndent = currentIndent;
    }
    closeBlocks(0);

    // pass2 - main code outside functions and classes
    f.clear(); 
    f.seekg(0); //reset file to beginning
    
    g << "\nint main() {\n";

    currentIndent = 0; 
    previousIndent = 0; 
    varCount = 0; //reset variables
    stackTop = -1; //from previous {}
    
    // to know if we already have a line read
    bool lineReady = false;

    while (true) {
        if (!lineReady) {
            if (!f.getline(s, 1000)) 
                break;
        }
        lineReady = false;

        char* cursor = s; 
        while (*cursor == ' ' || *cursor == '\t') 
            cursor++;
        if (*cursor == '\0' || *cursor == '#') 
            continue;
        currentIndent = getIndentation(s);
        
        // skip functions and classes
        if (strncmp(cursor, "def ", 4) == 0 || strncmp(cursor, "class ", 6) == 0) {
            int defIndent = currentIndent;
            while (f.getline(s, 1000)) {
                char* c2 = s; 
                while (*c2 == ' ' || *c2 == '\t') 
                    c2++;
                //exited function or class
                if (*c2 != '\0' && getIndentation(s) <= defIndent) { 
                   lineReady = true;
                   break; 
                }
            }
            continue;
        }
        closeBlocks(currentIndent);
        if (strncmp(cursor, "if ", 3) == 0 || strncmp(cursor, "elif ", 5) == 0 || strncmp(cursor, "else:", 5) == 0) { 
            conditionalLogic(s); 
            push(currentIndent, BLOCK_NORMAL); 
        }
        else if (strncmp(cursor, "for ", 4) == 0) { 
            forLogic(s); 
            push(currentIndent, BLOCK_NORMAL); 
        }
        else if (strncmp(cursor, "while ", 6) == 0) { 
            whileLogic(s); 
            push(currentIndent, BLOCK_NORMAL); 
        }
        else if (strstr(cursor, "print(")) 
            printingLogic(s);
        else if (strstr(cursor, "input(")) 
            inputLogic(s);
        else if (strchr(cursor, '=') && !strstr(cursor, "==")) 
            handleVariables(s);
        else if (strchr(cursor, '(')) 
            functionCallLogic(cursor);

        previousIndent = currentIndent;
    }

    closeBlocks(0);
    g << "return 0;\n}\n";
    f.close(); 
    g.close();
    return 0;
}
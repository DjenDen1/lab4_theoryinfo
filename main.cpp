#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <map>
#include <queue>
#include <bitset>
#include <algorithm>

using namespace std;

// Структура для узла дерева
struct Node {
    char ch;
    int freq;
    string code;
    Node* left;
    Node* right;
    
    Node(char c, int f) : ch(c), freq(f), left(nullptr), right(nullptr) {}
    Node(Node* l, Node* r) : ch('\0'), freq(l->freq + r->freq), left(l), right(r) {}
};


struct Compare {
    bool operator()(Node* a, Node* b) {
        return a->freq > b->freq;
    }
};


map<char, string> generateHuffmanCodes(Node* root, string code = "") {
    map<char, string> codes;
    
    if (!root) return codes;
    
    if (!root->left && !root->right) {
        codes[root->ch] = code;
        return codes;
    }
    

    auto leftCodes = generateHuffmanCodes(root->left, code + "0");
    auto rightCodes = generateHuffmanCodes(root->right, code + "1");
    
    codes.insert(leftCodes.begin(), leftCodes.end());
    codes.insert(rightCodes.begin(), rightCodes.end());
    
    return codes;
}

Node* buildHuffmanTree(map<char, int>& freq) {
    priority_queue<Node*, vector<Node*>, Compare> pq;
    
    for (auto& pair : freq) {
        pq.push(new Node(pair.first, pair.second));
    }
    
    while (pq.size() > 1) {
        Node* left = pq.top(); pq.pop();
        Node* right = pq.top(); pq.pop();
        
        Node* parent = new Node(left, right);
        pq.push(parent);
    }
    
    return pq.empty() ? nullptr : pq.top();
}


void shannonFano(vector<Node*>& nodes, int start, int end, string code = "") {
    if (start >= end) return;
    
    if (start == end - 1) {
        nodes[start]->code = code;
        return;
    }
    
    
    int total = 0;
    for (int i = start; i < end; i++) total += nodes[i]->freq;
    
    int half = total / 2;
    int sum = 0;
    int split = start;
    
    for (int i = start; i < end; i++) {
        sum += nodes[i]->freq;
        if (sum >= half) {
            split = i + 1;
            break;
        }
    }
    
    
    shannonFano(nodes, start, split, code + "0");
    shannonFano(nodes, split, end, code + "1");
}

map<char, string> generateShannonFanoCodes(map<char, int>& freq) {
    vector<Node*> nodes;
    for (auto& pair : freq) {
        nodes.push_back(new Node(pair.first, pair.second));
    }
    
    
    sort(nodes.begin(), nodes.end(), [](Node* a, Node* b) {
        return a->freq > b->freq;
    });
    
    
    shannonFano(nodes, 0, nodes.size());
    
    
    map<char, string> codes;
    for (auto node : nodes) {
        codes[node->ch] = node->code;
    }
    
    
    for (auto node : nodes) delete node;
    
    return codes;
}


map<char, string> generateCodes(map<char, int>& freq, int algorithm) {
    if (algorithm == 1) { 
        Node* root = buildHuffmanTree(freq);
        map<char, string> codes = generateHuffmanCodes(root);
        
        delete root;
        return codes;
    }
    else { 
        return generateShannonFanoCodes(freq);
    }
}


void archiveFile(const string& inputFile, const string& outputFile, int algorithm) {
    string algoName = (algorithm == 1) ? "Хаффмана" : "Шеннона-Фано";
    cout << "\nАрхивация [" << algoName << "]: " << inputFile << " -> " << outputFile << endl;
    
    
    ifstream in(inputFile, ios::binary);
    if (!in) {
        cout << "Ошибка: файл не найден!" << endl;
        return;
    }
    
    string data((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
    in.close();
    
    cout << "Размер файла: " << data.size() << " байт" << endl;
    
    
    map<char, int> freq;
    for (char c : data) freq[c]++;
    
    map<char, string> codes = generateCodes(freq, algorithm);
    
    
    cout << "\nТаблица кодов (" << algoName << "):" << endl;
    for (auto& pair : codes) {
        char ch = pair.first;
        if (ch == '\n') cout << "\\n";
        else if (ch == ' ') cout << "(пробел)";
        else if (ch == '\t') cout << "\\t";
        else if (ch == '\r') cout << "\\r";
        else cout << ch;
        cout << " -> " << pair.second << endl;
    }
    

    string encodedBits;
    for (char c : data) {
        encodedBits += codes[c];
    }
    
    // 6. Запись архива
    ofstream out(outputFile, ios::binary);
    

    out.put(static_cast<char>(algorithm)); 
    
    int numCodes = codes.size();
    out.write((char*)&numCodes, sizeof(numCodes));
    
    
    for (auto& pair : codes) {
        out.put(pair.first); 
        
        string code = pair.second;
        int codeLen = code.length();
        out.write((char*)&codeLen, sizeof(codeLen)); 
        
        
        while (code.length() % 8 != 0) code += "0";
        for (size_t i = 0; i < code.length(); i += 8) {
            bitset<8> bits(code.substr(i, 8));
            out.put(static_cast<char>(bits.to_ulong()));
        }
    }
    
    
    while (encodedBits.length() % 8 != 0) encodedBits += "0";
    for (size_t i = 0; i < encodedBits.length(); i += 8) {
        bitset<8> bits(encodedBits.substr(i, 8));
        out.put(static_cast<char>(bits.to_ulong()));
    }
    
    out.close();
    
    // 7. Статистика
    double originalBits = data.size() * 8;
    double compressedBits = encodedBits.length();
    double compressionRatio = compressedBits / originalBits * 100;
    
    cout << "\nСтатистика:" << endl;
    cout << "Исходный размер: " << originalBits << " бит" << endl;
    cout << "Закодированный размер: " << compressedBits << " бит" << endl;
    cout << "Коэффициент сжатия: " << compressionRatio << "%" << endl;
    cout << "Архив создан: " << outputFile << endl;
}

void unarchiveFile(const string& inputFile, const string& outputFile) {
    cout << "\nРазархивация: " << inputFile << " -> " << outputFile << endl;
    
    ifstream in(inputFile, ios::binary);
    if (!in) {
        cout << "Ошибка: архив не найден!" << endl;
        return;
    }
    
    
    char algoChar;
    in.get(algoChar);
    int algorithm = static_cast<int>(algoChar);
    string algoName = (algorithm == 1) ? "Хаффмана" : "Шеннона-Фано";
    cout << "Использованный алгоритм: " << algoName << endl;
    
    
    int numCodes;
    in.read((char*)&numCodes, sizeof(numCodes));
    
    // 3. Чтение таблицы кодов
    map<string, char> codeToChar;
    
    for (int i = 0; i < numCodes; i++) {
        char ch;
        in.get(ch); 
        
        int codeLen;
        in.read((char*)&codeLen, sizeof(codeLen)); 
        
        // Читаем код побитово
        string code;
        int bitsRead = 0;
        while (bitsRead < codeLen) {
            char byte;
            in.get(byte);
            bitset<8> bits(byte);
            
            for (int j = 7; j >= 0 && bitsRead < codeLen; j--) {
                code += (bits[j] ? '1' : '0');
                bitsRead++;
            }
        }
        
        codeToChar[code] = ch;
    }
    
    // 4. Чтение закодированных данных
    string encodedBits;
    char byte;
    while (in.get(byte)) {
        bitset<8> bits(byte);
        for (int i = 7; i >= 0; i--) {
            encodedBits += (bits[i] ? '1' : '0');
        }
    }
    in.close();
    

    ofstream out(outputFile, ios::binary);
    string currentCode;
    int decodedBytes = 0;
    
    for (char bit : encodedBits) {
        currentCode += bit;
        
        if (codeToChar.find(currentCode) != codeToChar.end()) {
            out.put(codeToChar[currentCode]);
            decodedBytes++;
            currentCode = "";
        }
    }
    
    out.close();
    cout << "Восстановлено байт: " << decodedBytes << endl;
    cout << "Файл восстановлен: " << outputFile << endl;
}

// Главное меню
int main() {
    cout << "ПРОСТОЙ АРХИВАТОР" << endl;
    
    while (true) {
        cout << "\n1. Архивировать файл (Хаффман)" << endl;
        cout << "2. Архивировать файл (Шеннон-Фано)" << endl;
        cout << "3. Разархивировать файл" << endl;
        cout << "4. Сравнить алгоритмы" << endl;
        cout << "5. Выход" << endl;
        cout << "Выберите: ";
        
        int choice;
        cin >> choice;
        
        if (choice == 1 || choice == 2) {
            string inputFile, outputFile;
            cout << "Введите имя файла: ";
            cin >> inputFile;
            cout << "Введите имя архива: ";
            cin >> outputFile;
            
            // choice=1 -> Хаффман, choice=2 -> Шеннон-Фано
            int algorithm = (choice == 1) ? 1 : 2;
            archiveFile(inputFile, outputFile, algorithm);
        }
        else if (choice == 3) {
            string inputFile, outputFile;
            cout << "Введите имя архива: ";
            cin >> inputFile;
            cout << "Введите имя для восстановленного файла: ";
            cin >> outputFile;
            
            unarchiveFile(inputFile, outputFile);
        }
        else if (choice == 4) {
            // Функция сравнения алгоритмов
            string testFile;
            cout << "Введите имя файла для сравнения: ";
            cin >> testFile;
            
            ifstream in(testFile, ios::binary);
            if (!in) {
                cout << "Ошибка: файл не найден!" << endl;
                continue;
            }
            
            string data((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
            in.close();
            
            
            map<char, int> freq;
            for (char c : data) freq[c]++;
            
            
            map<char, string> huffmanCodes = generateCodes(freq, 1);
            map<char, string> shannonCodes = generateCodes(freq, 2);
            
            
            double huffmanAvg = 0, shannonAvg = 0;
            double total = data.size();
            
            for (auto& pair : freq) {
                char ch = pair.first;
                double probability = pair.second / total;
                
                huffmanAvg += probability * huffmanCodes[ch].length();
                shannonAvg += probability * shannonCodes[ch].length();
            }
            
            cout << "\nСРАВНЕНИЕ АЛГОРИТМОВ:" << endl;
            cout << "Файл: " << testFile << " (" << data.size() << " байт)" << endl;
            cout << "Алгоритм Хаффмана:" << endl;
            cout << "  Средняя длина кода: " << huffmanAvg << " бит/символ" << endl;
            cout << "  Общий размер: " << (huffmanAvg * data.size()) << " бит" << endl;
            
            cout << "Алгоритм Шеннона-Фано:" << endl;
            cout << "  Средняя длина кода: " << shannonAvg << " бит/символ" << endl;
            cout << "  Общий размер: " << (shannonAvg * data.size()) << " бит" << endl;
            
            
        }
        else if (choice == 5) {
            break;
        }
        else {
            cout << "Неверный выбор!" << endl;
        }
    }
    
    return 0;
}
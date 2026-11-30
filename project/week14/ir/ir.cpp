#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <stdexcept>
using namespace std;

string toLowerCase(string text)
{
    for (int i = 0; i < text.size(); i++)
    {
        if (text[i] >= 'A' && text[i] <= 'Z')
        {
            text[i] = text[i] - 'A' + 'a';
        }
    }
    return text;
}

vector<string> tokenize(string text)
{
    vector<string> words;
    string word = "";

    for (char c : text)
    {
        if (c == ' ' || c == '\n' || c == '\t')
        {
            if (word != "")
            {
                words.push_back(word);
                word = "";
            }
        }
        else
        {
            word += c;
        }
    }

    if (word != "")
        words.push_back(word);

    return words;
}

class Document
{
public:
    string filename;
    vector<string> words;
    vector<double> tfVector;
    double similarity;

    Document(string filename)
    {
        this->filename = filename;
        similarity = 0.0;
    }

    void load(int preprocess)
    {
        ifstream file(filename);

        if (!file)
            throw runtime_error("파일을 열 수 없습니다: " + filename);

        string text = "";
        string line;

        while (getline(file, line))
            text += line + " ";

        if (preprocess == 2)
        {
            text = toLowerCase(text);
        }

        words = tokenize(text);
        file.close();
    }
};

int findWord(const vector<string> &vocabulary, string word)
{
    for (int i = 0; i < vocabulary.size(); i++)
    {
        if (vocabulary[i] == word)
            return i;
    }
    return -1;
}

vector<string> buildVocabulary(const vector<Document> &documents)
{
    vector<string> vocabulary;

    for (const Document &doc : documents)
    {
        for (string word : doc.words)
        {
            if (findWord(vocabulary, word) == -1)
                vocabulary.push_back(word);
        }
    }

    return vocabulary;
}

vector<double> makeTFVector(const vector<string> &words, const vector<string> &vocabulary)
{
    vector<double> tf(vocabulary.size(), 0.0);

    for (string word : words)
    {
        int index = findWord(vocabulary, word);
        if (index != -1)
            tf[index]++;
    }
    return tf;
}

vector<double> makeBinaryVector(const vector<string> &words, const vector<string> &vocabulary)
{
    vector<double> binary(vocabulary.size(), 0.0);

    for (string word : words)
    {
        int index = findWord(vocabulary, word);
        if (index != -1)
            binary[index] = 1;
    }

    return binary;
}

vector<double> makeSmoothingTFVector(const vector<string> &words, const vector<string> &vocabulary)
{
    vector<double> tf = makeTFVector(words, vocabulary);

    for (int i = 0; i < tf.size(); i++)
    {
        if (tf[i] > 0)
            tf[i] = 1 + log10(tf[i]);
    }

    return tf;
}

vector<double> makeIDFVector(const vector<Document> &documents, const vector<string> &vocabulary)
{
    vector<double> idf(vocabulary.size(), 0.0);

    for (int i = 0; i < vocabulary.size(); i++)
    {
        int count = 0;

        for (const Document &doc : documents)
        {
            if (findWord(doc.words, vocabulary[i]) != -1)
                count++;
        }

        if (count > 0)
            idf[i] = log10((double)documents.size() / count);
    }

    return idf;
}

vector<double> makeTFIDFVector(const vector<string> &words, const vector<string> &vocabulary, const vector<double> &idf)
{
    vector<double> tf = makeTFVector(words, vocabulary);

    if (words.size() == 0)
        return tf;

    for (int i = 0; i < tf.size(); i++)
    {
        tf[i] = tf[i] / words.size();
        tf[i] = tf[i] * idf[i];
    }

    return tf;
}

vector<double> makeVector(const vector<string> &words, const vector<string> &vocabulary, const vector<double> &idf, int mode)
{
    if (mode == 1)
        return makeTFVector(words, vocabulary);

    else if (mode == 2)
        return makeBinaryVector(words, vocabulary);

    else if (mode == 3)
        return makeSmoothingTFVector(words, vocabulary);

    else if (mode == 4)
        return makeTFIDFVector(words, vocabulary, idf);

    else
        throw runtime_error("잘못된 표현 방식입니다.");
}

double cosineSimilarity(const vector<double> &a, const vector<double> &b)
{
    double dot = 0.0;
    double normA = 0.0;
    double normB = 0.0;

    for (int i = 0; i < a.size(); i++)
    {
        dot += a[i] * b[i];
        normA += a[i] * a[i];
        normB += b[i] * b[i];
    }

    if (normA == 0 || normB == 0)
        return 0.0;

    return dot / (sqrt(normA) * sqrt(normB));
}

void printVector(const vector<double> &v)
{
    cout << "[ ";

    for (double value : v)
        cout << value << " ";

    cout << "]" << endl;
}

int main()
{
    try
    {
        int preprocess;
        int mode;

        cout << "전처리 방식을 선택하세요." << endl;
        cout << "1. 원본 유지" << endl;
        cout << "2. 소문자 변환" << endl;
        cout << "선택: ";

        if (!(cin >> preprocess))
            throw runtime_error("숫자를 입력하세요.");

        if (preprocess != 1 && preprocess != 2)
            throw runtime_error("잘못된 전처리 방식입니다.");

        cout << endl;
        cout << "Vector 표현 방식을 선택하세요." << endl;
        cout << "1. Count Vector" << endl;
        cout << "2. Binary Vector" << endl;
        cout << "3. Smoothing TF Vector" << endl;
        cout << "4. TF-IDF Vector" << endl;
        cout << "선택: ";

        if (!(cin >> mode))
            throw runtime_error("숫자를 입력하세요.");

        if (mode < 1 || mode > 4)
            throw runtime_error("잘못된 표현 방식입니다.");

        vector<Document> documents;

        documents.push_back(Document("doc1.txt"));
        documents.push_back(Document("doc2.txt"));
        documents.push_back(Document("doc3.txt"));
        documents.push_back(Document("doc4.txt"));

        for (Document &doc : documents)
            doc.load(preprocess);

        vector<string> vocabulary = buildVocabulary(documents);
        vector<double> idf = makeIDFVector(documents, vocabulary);

        cout << endl;
        cout << "Vocabulary" << endl;
        cout << "[ ";

        for (string word : vocabulary)
            cout << word << " ";
        cout << "]" << endl;

        for (Document &doc : documents)
            doc.tfVector = makeVector(doc.words, vocabulary, idf, mode);

        cout << endl;
        cout << "Document Vectors" << endl;

        for (Document &doc : documents)
        {
            cout << doc.filename << " ";
            printVector(doc.tfVector);
        }

        cout << endl;
        cout << "검색어를 입력하세요: ";

        string query;
        getline(cin >> ws, query);

        if (preprocess == 2)
        {
            query = toLowerCase(query);
        }

        vector<string> queryWords = tokenize(query);

        vector<double> queryVector = makeVector(queryWords, vocabulary, idf, mode);

        cout << "Query Vector ";
        printVector(queryVector);

        cout << endl;
        cout << "Search Result" << endl;

        for (Document &doc : documents)
        {
            doc.similarity = cosineSimilarity(queryVector, doc.tfVector);

            cout << doc.filename << " : " << doc.similarity << endl;
        }

        int bestIndex = 0;

        for (int i = 1; i < documents.size(); i++)
        {
            if (documents[i].similarity >
                documents[bestIndex].similarity)
                bestIndex = i;
        }

        cout << endl;

        if (documents[bestIndex].similarity == 0)
        {
            cout << "유사한 문서가 없습니다." << endl;
        }
        else
        {
            cout << "가장 유사한 문서: " << documents[bestIndex].filename << endl;
            cout << "유사도: " << documents[bestIndex].similarity << endl;
        }
    }
    catch (const exception &e)
    {
        cerr << "오류: " << e.what() << endl;
        return 1;
    }

    return 0;
}

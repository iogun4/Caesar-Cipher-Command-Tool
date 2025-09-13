#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "include/caesar_dec.h"
#include "include/caesar_enc.h"
#include "include/subst_dec.h"
#include "include/subst_enc.h"
#include "utils.h"

using namespace std;

// Initialize random number generator in .cpp file for ODR reasons
std::mt19937 Random::rng;

// Shifts each letter by a fixed amount, then wrapping around the alphabet
const string ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

// Function declarations go at the top of the file so we can call them
// anywhere in our program, such as in main or in other functions.
// Most other function declarations are in the included header
// files.

// When you add a new helper function, make sure to declare it up here!

/**
 * Print instructions for using the program.
 */
void printMenu();

int main() {
  Random::seed(time(NULL));
  vector<string> dictionary;
  ifstream inputFile("dictionary.txt");
  string command;
  string word;
  vector<string> quadgram;
  vector<int> counts;
  ifstream quadgramFile("english_quadgrams.txt");
  string line;

  // Load dictionary
  if (inputFile.is_open()) {
    while (getline(inputFile, word)) {
      if (!word.empty()) {
        dictionary.push_back(word);
      }
    }
    inputFile.close();
  }

  // Load quadgram data
  if (quadgramFile.is_open()) {
    while (getline(quadgramFile, line)) {
      stringstream ss(line);
      string quad;
      int count;
      if (getline(ss, quad, ',') && ss >> count) {
        quadgram.push_back(quad);
        counts.push_back(count);
      }
    }
    quadgramFile.close();
  }
  QuadgramScorer scorer(quadgram, counts);

  cout << "Welcome to Ciphers!" << endl;
  cout << "-------------------" << endl;
  cout << endl;
  printMenu();

  do {
    cout << endl << "Enter a command (case does not matter): ";
    getline(cin, command);

    if (command == "C" || command == "c") {
      caesarEncryptCommand();
    } else if (command == "D" || command == "d") {
      caesarDecryptCommand(dictionary);
    } else if (command == "R" || command == "r") {
      string seed_str;
      cout << "Enter a non-negative integer to seed the random number "
              "generator: ";
      getline(cin, seed_str);
      Random::seed(stoi(seed_str));
    } else if (command == "A" || command == "a") {
      applyRandSubstCipherCommand();
    } else if (command == "E" || command == "e") {
      computeEnglishnessCommand(scorer);
    } else if (command == "S" || command == "s") {
      decryptSubstCipherCommand(scorer);
    }

    cout << endl;

  } while (!(command == "x" || command == "X") && !cin.eof());

  return 0;
}

void printMenu() {
  cout << "Ciphers Menu" << endl;
  cout << "------------" << endl;
  cout << "C - Encrypt with Caesar Cipher" << endl;
  cout << "D - Decrypt Caesar Cipher" << endl;
  cout << "E - Compute English-ness Score" << endl;
  cout << "A - Apply Random Substitution Cipher" << endl;
  cout << "S - Decrypt Substitution Cipher from Console" << endl;
  cout << "F - Decrypt Substitution Cipher from File" << endl;
  cout << "R - Set Random Seed for Testing" << endl;
  cout << "X - Exit Program" << endl;
}

// "#pragma region" and "#pragma endregion" group related functions in this file
// to tell VSCode that these are "foldable". You might have noticed the little
// down arrow next to functions or loops, and that you can click it to collapse
// those bodies. This lets us do the same thing for arbitrary chunks!
#pragma region CaesarEnc

char rot(char c, int amount) {
  // Find the index characters from the alphabet string:
  size_t index = ALPHABET.find(c);

  // Finding the string:
  if (index == string::npos) {
    cerr << "Character not found in the alphabet." << endl;
    return c;
  }

  // Using character rotation and returning it:
  size_t rotatedIndex = (index + amount) % ALPHABET.size();
  return ALPHABET[rotatedIndex];
}

string rot(const string& line, int amount) {
  string result = "";

  // Converting alphabet to uppercase
  for (char c : line) {
    if (isalpha(c)) {
      result += rot(toupper(c), amount);
    }
    // Appending to a string
    else if (isspace(c)) {
      result += c;
    }
  }
  return result;
}

void caesarEncryptCommand() {
  string input;
  int amount;

  // Create prompt for encryption & get input from cin
  cout << "Enter the text to encrypt:" << endl;
  getline(cin, input);

  // Character rotation line
  cout << "Enter the number of characters to rotate by:" << endl;
  cin >> amount;
  cin.ignore();

  cout << rot(input, amount) << endl;
}

#pragma endregion CaesarEnc

#pragma region CaesarDec

void rot(vector<string>& strings, int amount) {
  for (string& s : strings) {
    string rotated = "";
    for (char c : s) {
      if (isalpha(c)) {
        char upper_c = toupper(c);
        int pos = upper_c - 'A';
        int new_pos = (pos + amount + 26) % 26;
        rotated += (char)('A' + new_pos);
      }
    }
    s = rotated;
  }
}

string clean(const string& s) {
  string result;

  // Removing all non-alphabetic characters
  for (char c : s) {
    if (isalpha(c)) {
      result += toupper(c);
    }
  }
  return result;
}

vector<string> splitBySpaces(const string& s) {
  vector<string> result;
  string word;

  for (char c : s) {
    if (c == ' ') {
      if (!word.empty()) {
        result.push_back(word);
        word.clear();
      }
    } else {
      word += c;
    }
  }

  if (!word.empty()) {
    result.push_back(word);
  }
  return result;
}

string joinWithSpaces(const vector<string>& words) {
  if (words.empty()) return "";

  string result = words[0];
  for (size_t i = 1; i < words.size(); ++i) {
    result += " " + words[i];
  }
  return result;
}

int numWordsIn(const vector<string>& words, const vector<string>& dict) {
  int count = 0;
  for (const string& word : words) {
    for (const string& entry : dict) {
      if (entry == word) {
        ++count;
        break;
      }
    }
  }
  return count;
}

void sortStrings(vector<string>& vec) {
  for (size_t i = 0; i < vec.size(); ++i) {
    size_t minIndex = i;
    for (size_t j = i + 1; j < vec.size(); ++j) {
      if (vec[j] < vec[minIndex]) {
        minIndex = j;
      }
    }
    if (minIndex != i) {
      string temp = vec[i];
      vec[i] = vec[minIndex];
      vec[minIndex] = temp;
    }
  }
}

void caesarDecryptCommand(const vector<string>& dict) {
  cout << "Enter the text to decrypt:" << endl;
  string input;
  getline(cin, input);

  vector<string> validDecryptions;

  for (int k = 0; k < 26; ++k) {
    vector<string> words = splitBySpaces(input);
    rot(words, k);

    int validCount = numWordsIn(words, dict);
    if (words.size() > 0 && validCount * 2 > static_cast<int>(words.size())) {
      validDecryptions.push_back(joinWithSpaces(words));
    }
  }

  if (validDecryptions.empty()) {
    cout << "No good decryptions found" << endl;
  } else {
    for (const string& result : validDecryptions) {
      cout << result << endl;
    }
  }
}

#pragma endregion CaesarDec

#pragma region SubstEnc

string applySubstCipher(const vector<char>& cipher, const string& s) {
  string result = "";

  for (char c : s) {
    if (isalpha(c)) {
      // Convert to uppercase and get position in alphabet
      char upper_c = toupper(c);

      // Get index (0-25)
      int pos = upper_c - 'A';

      // Apply substitution using the cipher vector
      result += cipher[pos];

    } else {
      // Keep non-alphabetic characters unchanged
      result += c;
    }
  }

  return result;
}

void applyRandSubstCipherCommand() {
  string input;

  cout << "Enter text to encrypt:" << endl;
  getline(cin, input);

  // Generate a random substitution cipher
  vector<char> randomCipher = genRandomSubstCipher();

  // Apply the cipher and output result
  string encrypted = applySubstCipher(randomCipher, input);
  cout << encrypted << endl;
}

#pragma endregion SubstEnc

#pragma region SubstDec

double scoreString(const QuadgramScorer& scorer, const string& s) {
  double result = 0.0;

  // Cleaning input, trying to keep uppercase letters
  string cleaned;
  for (char c : s) {
    if (isalpha(c)) {
      cleaned += toupper(c);
    }
  }

  // Scoring valid quadgrams
  for (size_t i = 0; i + 3 < cleaned.size(); ++i) {
    string quad = cleaned.substr(i, 4);
    result += scorer.getScore(quad);
  }

  return result;
}

void computeEnglishnessCommand(const QuadgramScorer& scorer) {
  string input;
  cout << "Enter a string for scoring:";
  getline(cin, input);

  double score = scoreString(scorer, input);

  if (score == 0.0 || input.length() < 4) {
    cout << "Input too short to score." << endl;
    return;
  }

  cout << score << endl;
}

vector<char> hillClimb(const QuadgramScorer& scorer, const string& ciphertext) {
  // Random key
  vector<char> key(26);
  for (int i = 0; i < 26; ++i) key[i] = 'A' + i;

  // Shuffling
  for (int i = 25; i > 0; --i) {
    int j = Random::randInt(i);
    swap(key[i], key[j]);
  }

  double bestScore = -1e9;
  int trialsWithoutImprovement = 0;

  while (trialsWithoutImprovement < 1000) {
    // Current key & swap two random letters
    vector<char> newKey = key;
    int i = Random::randInt(25);
    int j;
    do {
      j = Random::randInt(25);
    } while (j == i);
    swap(newKey[i], newKey[j]);

    // Apply new key to cipher
    string decrypted;
    for (char c : ciphertext) {
      if (isupper(c))
        decrypted += newKey[c - 'A'];
      else
        decrypted += c;
    }

    string cleaned;
    for (char c : decrypted) {
      if (isupper(c)) cleaned += c;
    }
    double score = scoreString(scorer, cleaned);

    if (score > bestScore) {
      key = newKey;
      bestScore = score;
      trialsWithoutImprovement = 0;
    } else {
      ++trialsWithoutImprovement;
    }
  }
  return key;
}

vector<char> decryptSubstCipher(const QuadgramScorer& scorer,
                                const string& ciphertext) {
  double bestScore = -1e9;
  vector<char> bestKey;

  for (int i = 0; i < 25; ++i) {
    vector<char> key = hillClimb(scorer, ciphertext);

    string decrypted;
    for (char c : ciphertext) {
      if (isupper(c))
        decrypted += key[c - 'A'];
      else
        decrypted += c;
    }

    double score = scoreString(scorer, decrypted);
    if (score > bestScore) {
      bestScore = score;
      bestKey = key;
    }
  }
  return bestKey;
}

void decryptSubstCipherCommand(const QuadgramScorer& scorer) {
  cout << "Enter ciphertext to decrypt: ";
  string ciphertext;
  getline(cin, ciphertext);

  vector<char> key = decryptSubstCipher(scorer, ciphertext);

  string decrypted;
  for (char c : ciphertext) {
    if (isupper(c))
      decrypted += key[c - 'A'];
    else
      decrypted += c;
  }

  double score = scoreString(scorer, decrypted);
  cout << decrypted << endl;
  cout << score << endl;
}

#pragma endregion SubstDec

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <functional>
#include <bitset>
#include <cmath>

using namespace std;

const int ROUNDS = 64;
const int KEY_EXPANSION_SIZE = 2048;
const int SBOX_SIZE = 256;
const int PBOX_SIZE = 512;

vector<unsigned char> generate_sbox(const string& key) {
    vector<unsigned char> sbox(SBOX_SIZE);
    for (int i = 0; i < SBOX_SIZE; i++) sbox[i] = i;
    
    unsigned char key_hash = 0;
    for (char c : key) key_hash ^= c;
    
    for (int i = 0; i < SBOX_SIZE * 8; i++) {
        int idx1 = (i * key_hash + key[i % key.size()]) % SBOX_SIZE;
        int idx2 = (idx1 * 7 + key_hash + i) % SBOX_SIZE;
        swap(sbox[idx1], sbox[idx2]);
    }
    
    return sbox;
}

vector<int> generate_pbox(const string& key) {
    vector<int> pbox(PBOX_SIZE);
    for (int i = 0; i < PBOX_SIZE; i++) pbox[i] = i;
    
    unsigned long seed = 0;
    for (char c : key) seed = (seed << 5) ^ c;
    
    for (int i = PBOX_SIZE - 1; i > 0; i--) {
        int j = (seed * i + key[i % key.size()]) % (i + 1);
        swap(pbox[i], pbox[j]);
    }
    
    return pbox;
}

vector<unsigned char> expand_key(const string& key, int size) {
    vector<unsigned char> expanded(size);
    vector<unsigned char> temp_key(size);
    
    for (int i = 0; i < size; i++) {
        temp_key[i] = key[i % key.size()];
    }
    
    for (int round = 0; round < 13; round++) {
        for (int i = 0; i < size; i++) {
            int prev = (i > 0) ? temp_key[i-1] : temp_key[size-1];
            int next = (i < size-1) ? temp_key[i+1] : temp_key[0];
            
            expanded[i] = (temp_key[i] * 3 + prev * 5 + next * 7 + 
                          key[(i + round) % key.size()] * 11) % 256;
            
            expanded[i] = (expanded[i] << 3) | (expanded[i] >> 5);
            expanded[i] ^= (i * round + key[i % key.size()]) % 256;
        }
        temp_key = expanded;
    }
    
    return expanded;
}

unsigned char feistel_function(unsigned char data, unsigned char key_byte, int round) {
    unsigned char result = data;
    
    result = (result + key_byte * 3) % 256;
    result = (result << 4) | (result >> 4);
    result ^= (key_byte * 7 + round * 13) % 256;
    result = (result * 5 + 17) % 256;
    result = (result << 1) | (result >> 7);
    result ^= (key_byte * 11 + round * 19) % 256;
    result = (result * 9 + 23) % 256;
    result = (result << 3) | (result >> 5);
    result ^= (key_byte * 13 + round * 29) % 256;
    
    return result;
}

vector<unsigned char> process_block(const vector<unsigned char>& block, 
                                  const vector<unsigned char>& expanded_key,
                                  const vector<unsigned char>& sbox,
                                  const vector<int>& pbox,
                                  bool encrypt) {
    vector<unsigned char> result = block;
    int key_index = 0;
    
    for (int round = 0; round < ROUNDS; round++) {
        vector<unsigned char> temp_result = result;
        
        for (int i = 0; i < result.size(); i++) {
            if (encrypt) {
                unsigned char key_byte = expanded_key[(key_index + round * i) % expanded_key.size()];
                result[i] = feistel_function(result[i], key_byte, round);
                
                if (i > 0) {
                    result[i] ^= result[i-1];
                    result[i] = (result[i] + result[0]) % 256;
                }
                
                result[i] = sbox[result[i]];
            }
        }
        
        if (result.size() >= 2) {
            for (int i = 0; i < result.size() - 1; i += 2) {
                unsigned char left = result[i];
                unsigned char right = result[i+1];
                
                if (encrypt) {
                    right ^= feistel_function(left, expanded_key[(round + i) % expanded_key.size()], round);
                    left ^= feistel_function(right, expanded_key[(round + i + 1) % expanded_key.size()], round);
                } else {
                    left ^= feistel_function(right, expanded_key[(ROUNDS - round - 1 + i + 1) % expanded_key.size()], ROUNDS - round - 1);
                    right ^= feistel_function(left, expanded_key[(ROUNDS - round - 1 + i) % expanded_key.size()], ROUNDS - round - 1);
                }
                
                result[i] = left;
                result[i+1] = right;
            }
        }
        
        vector<unsigned char> pbox_result(result.size());
        for (int i = 0; i < result.size() && i < PBOX_SIZE; i++) {
            int target_pos = encrypt ? pbox[i] : i;
            for (int j = 0; j < PBOX_SIZE; j++) {
                if (pbox[j] == i) {
                    if (!encrypt) target_pos = j;
                    break;
                }
            }
            if (target_pos < result.size()) {
                pbox_result[target_pos] = result[i];
            }
        }
        
        result = pbox_result;
        
        for (int i = result.size() - 1; i >= 0; i--) {
            if (!encrypt) {
                result[i] = sbox[result[i]];
                
                if (i > 0) {
                    result[i] = (result[i] - result[0] + 256) % 256;
                    result[i] ^= result[i-1];
                }
                
                unsigned char key_byte = expanded_key[(key_index + (ROUNDS - round - 1) * i) % expanded_key.size()];
                result[i] = feistel_function(result[i], key_byte, ROUNDS - round - 1);
            }
            
            result[i] ^= expanded_key[(round * 17 + i * 23) % expanded_key.size()];
            result[i] = (result[i] + expanded_key[(round * 19 + i * 29) % expanded_key.size()]) % 256;
            result[i] = (result[i] << 2) | (result[i] >> 6);
            result[i] ^= expanded_key[(round * 31 + i * 37) % expanded_key.size()];
        }
        
        key_index = (key_index + result.size() * 7) % expanded_key.size();
    }
    
    return result;
}

vector<unsigned char> encrypt_block(const vector<unsigned char>& block,
                                  const vector<unsigned char>& expanded_key,
                                  const vector<unsigned char>& sbox,
                                  const vector<int>& pbox) {
    return process_block(block, expanded_key, sbox, pbox, true);
}

vector<unsigned char> decrypt_block(const vector<unsigned char>& block,
                                  const vector<unsigned char>& expanded_key,
                                  const vector<unsigned char>& sbox,
                                  const vector<int>& pbox) {
    return process_block(block, expanded_key, sbox, pbox, false);
}

vector<unsigned char> add_padding(const vector<unsigned char>& data, int block_size) {
    vector<unsigned char> padded = data;
    int padding_size = block_size - (data.size() % block_size);
    
    if (padding_size == 0) padding_size = block_size;
    
    for (int i = 0; i < padding_size; i++) {
        padded.push_back(static_cast<unsigned char>(padding_size));
    }
    
    return padded;
}

vector<unsigned char> remove_padding(const vector<unsigned char>& data) {
    if (data.empty()) return data;
    
    unsigned char padding_size = data[data.size() - 1];
    
    if (padding_size > 0 && padding_size <= data.size()) {
        bool valid_padding = true;
        for (int i = data.size() - padding_size; i < data.size(); i++) {
            if (data[i] != padding_size) {
                valid_padding = false;
                break;
            }
        }
        
        if (valid_padding) {
            return vector<unsigned char>(data.begin(), data.end() - padding_size);
        }
    }
    
    return data;
}

vector<unsigned char> encrypt_data(const vector<unsigned char>& data, const string& key) {
    vector<unsigned char> expanded_key = expand_key(key, KEY_EXPANSION_SIZE);
    vector<unsigned char> sbox = generate_sbox(key);
    vector<int> pbox = generate_pbox(key);
    
    const int BLOCK_SIZE = 64;
    vector<unsigned char> padded_data = add_padding(data, BLOCK_SIZE);
    vector<unsigned char> encrypted;
    
    for (size_t i = 0; i < padded_data.size(); i += BLOCK_SIZE) {
        vector<unsigned char> block(padded_data.begin() + i, 
                                   padded_data.begin() + min(i + BLOCK_SIZE, padded_data.size()));
        
        vector<unsigned char> encrypted_block = encrypt_block(block, expanded_key, sbox, pbox);
        encrypted.insert(encrypted.end(), encrypted_block.begin(), encrypted_block.end());
    }
    
    for (int i = 0; i < encrypted.size(); i++) {
        encrypted[i] ^= expanded_key[i % expanded_key.size()];
        encrypted[i] = (encrypted[i] << 5) | (encrypted[i] >> 3);
        encrypted[i] += expanded_key[(i * 3) % expanded_key.size()];
        encrypted[i] ^= expanded_key[(i * 7) % expanded_key.size()];
    }
    
    vector<unsigned char> final_encrypted(encrypted.size());
    for (int i = 0; i < encrypted.size(); i++) {
        int swap_idx = (i * 11 + expanded_key[i % expanded_key.size()]) % encrypted.size();
        final_encrypted[swap_idx] = encrypted[i];
    }
    
    return final_encrypted;
}

vector<unsigned char> decrypt_data(const vector<unsigned char>& data, const string& key) {
    vector<unsigned char> expanded_key = expand_key(key, KEY_EXPANSION_SIZE);
    vector<unsigned char> sbox = generate_sbox(key);
    vector<int> pbox = generate_pbox(key);
    
    vector<unsigned char> unswapped_data(data.size());
    for (int i = 0; i < data.size(); i++) {
        int swap_idx = (i * 11 + expanded_key[i % expanded_key.size()]) % data.size();
        unswapped_data[i] = data[swap_idx];
    }
    
    vector<unsigned char> decrypted = unswapped_data;
    
    for (int i = decrypted.size() - 1; i >= 0; i--) {
        decrypted[i] ^= expanded_key[(i * 7) % expanded_key.size()];
        decrypted[i] = (decrypted[i] - expanded_key[(i * 3) % expanded_key.size()] + 256) % 256;
        decrypted[i] = (decrypted[i] >> 5) | (decrypted[i] << 3);
        decrypted[i] ^= expanded_key[i % expanded_key.size()];
    }
    
    const int BLOCK_SIZE = 64;
    vector<unsigned char> decrypted_blocks;
    
    for (size_t i = 0; i < decrypted.size(); i += BLOCK_SIZE) {
        vector<unsigned char> block(decrypted.begin() + i, 
                                   decrypted.begin() + min(i + BLOCK_SIZE, decrypted.size()));
        
        vector<unsigned char> decrypted_block = decrypt_block(block, expanded_key, sbox, pbox);
        decrypted_blocks.insert(decrypted_blocks.end(), decrypted_block.begin(), decrypted_block.end());
    }
    
    return remove_padding(decrypted_blocks);
}

vector<unsigned char> read_file(const string& filename) {
    ifstream file(filename, ios::binary);
    if (!file) throw runtime_error("Cannot open file: " + filename);
    
    file.seekg(0, ios::end);
    size_t size = file.tellg();
    file.seekg(0, ios::beg);
    
    vector<unsigned char> buffer(size);
    file.read(reinterpret_cast<char*>(buffer.data()), size);
    return buffer;
}

void write_file(const string& filename, const vector<unsigned char>& data) {
    ofstream file(filename, ios::binary);
    if (!file) throw runtime_error("Cannot write file: " + filename);
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
}

int main(int argc, char* argv[]) {
    if (argc != 5) {
        cout << "Usage: " << argv[0] << " -e|-d input output key" << endl;
        return 1;
    }
    
    string mode = argv[1];
    string input_file = argv[2];
    string output_file = argv[3];
    string key = argv[4];
    
    try {
        vector<unsigned char> data = read_file(input_file);
        vector<unsigned char> result;
        
        if (mode == "-e") {
            result = encrypt_data(data, key);
            cout << "File encrypted: " << input_file << " -> " << output_file << endl;
        } else if (mode == "-d") {
            result = decrypt_data(data, key);
            cout << "File decrypted: " << input_file << " -> " << output_file << endl;
        } else {
            cerr << "Invalid mode. Use -e for encrypt or -d for decrypt." << endl;
            return 1;
        }
        
        write_file(output_file, result);
        
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }
    
    return 0;
}

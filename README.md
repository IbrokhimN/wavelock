# WaveLock

<p align="center">
  <a href="https://isocpp.org/">
    <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white" alt="C++17">
  </a>
  <img src="https://img.shields.io/badge/build-passing-4CAF50?style=for-the-badge&logo=githubactions&logoColor=white" alt="Build">
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/license-MIT-lightgrey?style=for-the-badge&logo=open-source-initiative&logoColor=white" alt="License: MIT">
  </a>
  <img src="https://img.shields.io/badge/platform-Linux%20%7C%20macOS%20%7C%20Windows-333333?style=for-the-badge&logo=linux&logoColor=white" alt="Platforms">
</p>




WaveLock is an experimental **symmetric file encryptor** written in C++.  
It uses a custom Feistel-like construction with **S-boxes, P-boxes, and key expansion**, designed for learning and showcasing cryptography skills.

---

## Features 
- Symmetric encryption / decryption of files  
- Custom **Wave Cipher** algorithm with 64 rounds  
- Feistel-like function for strong byte diffusion  
- S-box and P-box transformations based on the key  
- PKCS-like padding for arbitrary file sizes  
- CLI tool: encrypt (`-e`) and decrypt (`-d`)  
- Cross-platform: Linux, Windows (`.exe`), macOS  
- Single-file implementation (~1 file, easy to embed in projects)  

---

## Quick Start 

### Linux/macOS
```bash
# Compile
g++ -std=c++17 main.cpp -O2 -o wavelock

# Encrypt
./wavelock -e input.txt secret.enc myKey123

# Decrypt
./wavelock -d secret.enc decrypted.txt myKey123
````

### Windows (MinGW)

```bash
g++ -std=c++17 main.cpp -O2 -o wavelock.exe
wavelock.exe -e input.txt secret.enc myKey123
wavelock.exe -d secret.enc decrypted.txt myKey123
```

### CLI Usage

```
Usage: wavelock -e|-d <input> <output> <key>

  -e    encrypt input -> output using key
  -d    decrypt input -> output using key
```

---

## How It Works 

1. **Key Expansion** — expands your key to a large array of bytes for all rounds
2. **S-box Generation** — permutation of 0..255 based on key
3. **P-box Generation** — byte positions shuffle based on key
4. **Feistel Function** — nonlinear byte mixing with rotations and XOR
5. **Rounds** — 64 rounds of transformations per block (64 bytes each)
6. **Final Permutation** — XOR, rotations, and swaps for extra diffusion

> This is an educational project, not recommended for production security.

---

## Portfolio

* Implemented a **custom symmetric encryption algorithm** from scratch
* **Single-file C++ project**, demonstrating mastery of memory & bit manipulation
* Cross-platform support and CLI integration
* Modular code: S-box, P-box, Feistel function, key expansion
* Ready for **portfolio demo** on GitHub or interviews


## License

MIT License — feel free to fork, use, or modify for personal/educational projects.

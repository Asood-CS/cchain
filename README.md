<p align="center">
  <img src="assets/banner.svg" alt="CChain" width="100%">
</p>

A Bitcoin-style blockchain built from scratch in C. Blockchain implementation is handwritten, with AI only primarily used for debugging and repository maintenance. 

CChain implements the main pieces of Bitcoin's ledger directly in C: UTXO-based transactions, ECDSA signatures over secp256k1, Proof-of-Work mining, hash-linked blocks, Merkle trees with inclusion proofs, and full chain validation. The aim is to understand how these fit together at the level of pointers, memory and hashes, without relying on a framework.

---

## Architecture

```mermaid
flowchart LR
    subgraph B1["Block N-1"]
        direction TB
        T1["Coinbase → Tx → Tx"] --> R1["Merkle root"]
        R1 --> H1["hash = SHA256(prevHash ‖ root ‖ nonce)<br/>starts with 00"]
    end
    subgraph B2["Block N"]
        direction TB
        T2["Coinbase → Tx → Tx"] --> R2["Merkle root"]
        R2 --> H2["hash = SHA256(prevHash ‖ root ‖ nonce)<br/>starts with 00"]
    end
    H1 -- "becomes prevHash" --> H2
```

```mermaid
flowchart LR
    U["UTXO<br/>100 coins → Alice"] --> T["Transaction<br/>signed by Alice"]
    T --> O1["33 coins → Bob"]
    T --> O2["67 coins → Alice (change)"]
```

- **Wallets** hold a secp256k1 key pair. Outputs are locked to the owner's 33-byte compressed public key.
- **Transactions** spend UTXOs and create new outputs, with a change output back to the sender. The `txid` is the SHA-256 of the inputs, outputs and block number, and the sender signs the hash of the `txid`.
- **Blocks** start with a coinbase reward, are mined until the hash meets the difficulty (`DIFFICULTY` leading hex zeros), and store the previous block's hash.
- **Chain validation** walks the chain and checks every hash link, recomputes every `txid`, verifies every signature against the key of the output being spent, and recomputes each Merkle root, block hash and difficulty.

---

## Getting Started

You need a C11 compiler (`clang` or `gcc`), `make`, and [CMake](https://cmake.org/) 3.22+ to build [libsecp256k1](https://github.com/bitcoin-core/secp256k1), which is included as a git submodule.

```bash
git clone --recurse-submodules https://github.com/Asood-CS/cchain.git
cd cchain
make && ./blockchain    # debug build with AddressSanitizer + UBSan
make release            # optimised build, no sanitizers
```

The first `make` builds `libsecp256k1` into `build/secp256k1/`. `make clean` removes the binary, and `make distclean` also removes the library build.

### Demo

`./blockchain` runs a scripted demo with three wallets (Alice, Bob and Carol). Keys are random, so hashes change on every run.

```
Block 1:
Block successfully mined in 0.001748 seconds, after 204 attempts
Current Hash: 00b1f355bd39a5a9 | Previous Hash:  | Nonce: 204
...
Attempting to overspend
Insufficient funds for transaction

Using Alice's signature to verify her valid transaction to Carol: VERIFIED
Attempting to verify Alice's transaction with Bob's key: REJECTED
Verifying a signature with an altered transaction amount: REJECTED

Attempting a Merkle proof for the second transaction in block 3: VERIFIED
Altering the root hash and reattempting a Merkle proof: REJECTED

Validating the entire chain as is: VERIFIED
Changing a transaction amount in the first block and validating: REJECTED
Validating the chain after restoring all changes: VERIFIED

Total coins in the system: 300 coins
Sum of all UTXOs: 300
```

---

## Project Structure

```
.
├── main.c                 # Demo driver
├── structures.h           # Core data structures
├── wallet.c / .h          # Key generation
├── transaction.c / .h     # Coinbase, transactions, txids, signing and verification
├── utxo.c / .h            # UTXO set and balances
├── merkle.c / .h          # Merkle trees and inclusion proofs
├── block.c / .h           # Mining, blocks and chain validation
├── hash.c / .h            # SHA-256 helper
├── sha256.c / .h          # SHA-256 implementation (third-party)
├── assets/                # README banner
├── external/secp256k1/    # bitcoin-core/secp256k1 (git submodule)
└── Makefile
```

---

## Known Limitations

CChain is a learning project, not production software.

- **Single process, in memory:** no persistence, networking or peer-to-peer consensus.
- **Fixed difficulty:** there is no difficulty adjustment or timestamp in the block header.
- **Simplified header:** the block hash covers the previous hash, Merkle root and nonce only.
- **Fixed-size buffers:** `txid` preimages are built in a 1000-byte buffer, which limits the number of inputs and outputs per transaction.
- **One signature per transaction**, rather than one per input as in Bitcoin.

---

## Acknowledgements

- **SHA-256:** `sha256.c` and `sha256.h` come from [983/SHA-256](https://github.com/983/SHA-256), released under [The Unlicense](https://unlicense.org/).
- **secp256k1:** [bitcoin-core/secp256k1](https://github.com/bitcoin-core/secp256k1) (MIT License), the elliptic-curve library used by Bitcoin Core. Key generation follows its ECDSA example.
- The design follows the [Bitcoin whitepaper](https://bitcoin.org/bitcoin.pdf) by Satoshi Nakamoto.

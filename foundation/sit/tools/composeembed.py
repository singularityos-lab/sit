import base64
import struct
import sys


def encoded(data):
    text = base64.b64encode(data).decode("ascii")
    chunks = [text[i:i + 96] for i in range(0, len(text), 96)] or [""]
    return " +\n        ".join("\"" + chunk + "\"" for chunk in chunks)


def main():
    if len(sys.argv) != 6:
        sys.exit("usage: composeembed.py OUTPUT SEQUENCES CHARS MAX_SEQ_LEN N_INDEX_SIZE")
    output, sequences_path, chars_path = sys.argv[1:4]
    max_seq_len = int(sys.argv[4])
    n_index_size = int(sys.argv[5])
    sequences = open(sequences_path, "rb").read()
    chars = open(chars_path, "rb").read()
    if len(sequences) % 2 != 0:
        sys.exit(f"{sequences_path}: odd size")
    data_size = len(sequences) // 2
    words = struct.unpack(f"<{data_size}H", sequences)
    stride = max_seq_len + 2
    if words[1] != n_index_size * stride:
        sys.exit("index size does not match the sequence data")
    for row in range(n_index_size):
        offsets = words[row * stride + 1:(row + 1) * stride]
        if list(offsets) != sorted(offsets) or offsets[-1] > data_size:
            sys.exit(f"index row {row} is not ordered")
    if words[(n_index_size - 1) * stride + stride - 1] != data_size:
        sys.exit("the last index row does not end at the data size")
    lines = [
        "package sit",
        "",
        "/// The longest sequence of the builtin compose table.",
        f"fn composeBuiltinMaxSeqLen() i32 {{ {max_seq_len} }}",
        "",
        "/// The rows of the index of the builtin compose table.",
        f"fn composeBuiltinIndexSize() i32 {{ {n_index_size} }}",
        "",
        "/// The 16-bit words of the builtin compose table.",
        f"fn composeBuiltinDataSize() i32 {{ {data_size} }}",
        "",
        "/// The bytes of the values of the builtin compose table.",
        f"fn composeBuiltinCharCount() i32 {{ {len(chars)} }}",
        "",
        "/// The builtin compose sequences, little-endian 16-bit words, base64 encoded.",
        "fn composeBuiltinSequencesBase64() String {",
        "    " + encoded(sequences),
        "}",
        "",
        "/// The builtin compose values, NUL separated UTF-8, base64 encoded.",
        "fn composeBuiltinCharsBase64() String {",
        "    " + encoded(chars),
        "}",
    ]
    open(output, "w").write("\n".join(lines) + "\n")


main()

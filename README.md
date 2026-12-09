# CN Lab Hub - Computer Networks experiments, exam ready

Every experiment folder is self-contained. Download one folder and you have everything needed to solve it in the exam:

| File | What it is |
|---|---|
| `Question.txt` | the question / problem statement |
| `Guide.txt` | step-by-step instructions with the exact commands, expected output, common errors, a beginner-friendly explanation of the concept, and viva questions with answers |
| code (`.java` / `.cpp` / `Commands.txt`) | very beginner-friendly code, question written in the header comments |
| `.pkt` | Cisco Packet Tracer file (experiments 2a, 2b, 8, 9, 15) - made in Packet Tracer 9.0.0, open in 9.0 or newer |
| `.pcapng` | Wireshark capture of the working program (network programs) - open in Wireshark |

Experiments: 1, 2a, 2b, 3, 4, 5, 6, 7, 8, 9, 10a, 10b, 11a, 11b, 12a, 12b, 13, 14, 15, 16, 17, 18, 19.

The website (`index.html`) is generated from the experiment folders with `py -3.11 tools/build.py <folder>`.

Notes
- In the guides, `C:\path\to\Experiment_N` means "wherever you saved that experiment folder".
- Windows + Java (JDK 17+) + a C++ compiler (g++) + Wireshark + Cisco Packet Tracer 9 are the tools used.

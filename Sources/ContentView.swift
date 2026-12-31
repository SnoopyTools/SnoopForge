import SwiftUI

struct ContentView: View {
    @State private var a = 20
    @State private var b = 22
    @State private var result = "—"
    @State private var method = ""
    @State private var methodOK = false

    var body: some View {
        NavigationStack {
            Form {
                Section("Inputs") {
                    Stepper("a = \(a)", value: $a, in: 0...1000)
                    Stepper("b = \(b)", value: $b, in: 0...1000)
                }

                Section("On-device execution") {
                    Button {
                        run()
                    } label: {
                        Label("Run native code on device", systemImage: "cpu")
                    }

                    LabeledContent("Result") {
                        Text(result)
                            .font(.title3.monospacedDigit().bold())
                            .foregroundStyle(result == "\(a + b)" ? .green : .primary)
                    }

                    if !method.isEmpty {
                        LabeledContent("JIT path") {
                            Text(method)
                                .font(.footnote)
                                .foregroundStyle(methodOK ? .green : .red)
                        }
                    }
                }

                Section {
                    Text("""
                    Stage 0. This writes two ARM64 instructions \
                    (add w0, w0, w1 / ret) into fresh memory at runtime, \
                    marks it executable, and jumps into it.

                    If Result turns green and equals a + b, your phone just \
                    ran code that did not exist when the app was built — the \
                    foundation for on-device compiling and live hot-swap.
                    """)
                    .font(.footnote)
                    .foregroundStyle(.secondary)
                }
            }
            .navigationTitle("SnoopForge")
        }
    }

    private func run() {
        var m: Int32 = 0
        let r = jit_run_add(Int32(a), Int32(b), &m)
        result = "\(r)"
        switch m {
        case 1: method = "MAP_JIT + write-protect toggle"; methodOK = true
        case 2: method = "RWX mmap"; methodOK = true
        case 3: method = "mmap RW → mprotect RX"; methodOK = true
        default: method = "failed — JIT not available"; methodOK = false
        }
    }
}

#Preview {
    ContentView()
}

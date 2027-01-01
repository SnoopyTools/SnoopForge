import SwiftUI

struct ContentView: View {
    @State private var a = 20
    @State private var b = 22
    @State private var result = "—"
    @State private var winningPath = 0
    @State private var report = ""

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
                            .foregroundStyle(
                                winningPath > 0 && result == "\(a + b)" ? .green : .primary
                            )
                    }
                }

                if !report.isEmpty {
                    Section("Diagnostic log") {
                        Text(report)
                            .font(.system(.footnote, design: .monospaced))
                            .textSelection(.enabled)
                            .frame(maxWidth: .infinity, alignment: .leading)
                    }
                }

                Section {
                    Text("""
                    Each path is fault-guarded: if it crashes, it's caught and \
                    logged instead of taking the app down. Tell me which path \
                    (if any) says "executed OK" and I'll wire the compiler to it.
                    """)
                    .font(.footnote)
                    .foregroundStyle(.secondary)
                }
            }
            .navigationTitle("SnoopForge")
        }
    }

    private func run() {
        var method: Int32 = 0
        var buf = [CChar](repeating: 0, count: 2048)
        let r = jit_run_add(Int32(a), Int32(b), &method, &buf, 2048)
        result = "\(r)"
        winningPath = Int(method)
        report = String(cString: buf)
    }
}

#Preview {
    ContentView()
}

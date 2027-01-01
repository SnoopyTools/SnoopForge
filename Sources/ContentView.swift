import SwiftUI

struct ContentView: View {
    @State private var src = """
    int go(int a, int b) {
        return a * b + 7;
    }
    """
    @State private var fname = "go"
    @State private var a = 6
    @State private var b = 7
    @State private var result = "—"
    @State private var ok = false
    @State private var report = ""

    var body: some View {
        NavigationStack {
            Form {
                Section("C source") {
                    TextEditor(text: $src)
                        .font(.system(.footnote, design: .monospaced))
                        .frame(minHeight: 150)
                        .autocorrectionDisabled()
                        .textInputAutocapitalization(.never)
                    TextField("function name", text: $fname)
                        .autocorrectionDisabled()
                        .textInputAutocapitalization(.never)
                }

                Section("Call") {
                    Stepper("a = \(a)", value: $a, in: 0...1000)
                    Stepper("b = \(b)", value: $b, in: 0...1000)
                    Button {
                        run()
                    } label: {
                        Label("Compile & run on device", systemImage: "hammer")
                    }
                    LabeledContent("Result") {
                        Text(result)
                            .font(.title3.monospacedDigit().bold())
                            .foregroundStyle(ok ? .green : .primary)
                    }
                }

                if !report.isEmpty {
                    Section("Log") {
                        Text(report)
                            .font(.system(.caption, design: .monospaced))
                            .textSelection(.enabled)
                            .frame(maxWidth: .infinity, alignment: .leading)
                    }
                }

                Section {
                    Text("""
                    This compiles the C above into machine code on the phone \
                    with TinyCC, then calls \(fname)(a, b). No computer, no \
                    precompiled binary — the code is built and run on device.
                    """)
                    .font(.footnote)
                    .foregroundStyle(.secondary)
                }
            }
            .navigationTitle("SnoopForge")
        }
    }

    private func run() {
        let lib = Bundle.main.resourcePath ?? ""
        var okc: Int32 = 0
        var buf = [CChar](repeating: 0, count: 4096)
        let r = snoop_compile_run(lib, src, fname, Int32(a), Int32(b), &okc, &buf, 4096)
        result = "\(r)"
        ok = okc != 0
        report = String(cString: buf)
    }
}

#Preview {
    ContentView()
}

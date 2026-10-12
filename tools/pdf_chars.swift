// Prints each text line of a PDF with the horizontal position of every character, as rendered.
// Used by chords_above.py to place chords exactly where a document shows them.
//
//     swift tools/pdf_chars.swift <file.pdf>
//
// Output: one JSON object per line: {"page": ..., "y": ..., "text": ...,
//     "x": [start of each character..., end of last]}, in no particular order (PDFKit's order)

import Foundation
import PDFKit

guard CommandLine.arguments.count == 2, let document = PDFDocument(url: URL(fileURLWithPath: CommandLine.arguments[1])) else {
    FileHandle.standardError.write("usage: swift pdf_chars.swift <file.pdf>\n".data(using: .utf8)!)
    exit(1)
}

for pageIndex in 0..<document.pageCount {
    guard let page = document.page(at: pageIndex) else { continue }
    // The page's text includes line breaks but its character bounds don't, so the text without
    // its line breaks lines up index for index with the bounds. Lines are then split where the
    // vertical position jumps.
    let units = Array((page.string ?? "").utf16).filter { $0 != 10 && $0 != 13 }
    var line = [UInt16]()
    var xs = [Double]()
    var end = 0.0
    var lineY = 0.0

    func flush() {
        let text = String(decoding: line, as: UTF16.self)
        if !text.trimmingCharacters(in: .whitespaces).isEmpty {
            let object: [String: Any] = ["page": pageIndex, "y": lineY, "text": text, "x": xs + [end]]
            let data = try! JSONSerialization.data(withJSONObject: object)
            print(String(decoding: data, as: UTF8.self))
        }
        line.removeAll()
        xs.removeAll()
    }

    for i in 0..<min(units.count, page.numberOfCharacters) {
        let bounds = page.characterBounds(at: i)
        if !line.isEmpty && abs(Double(bounds.midY) - lineY) > 8 {
            flush()
        }
        if line.isEmpty {
            lineY = Double(bounds.midY)
        }
        line.append(units[i])
        xs.append(Double(bounds.minX))
        end = Double(bounds.maxX)
    }
    flush()
}

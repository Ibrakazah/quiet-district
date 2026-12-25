// guard СЕК программа ключи... : запускает и убивает сразу, если у программы появилось видимое окно или она вышла вперёд
import AppKit
import CoreGraphics
let a = CommandLine.arguments; let p = Process(); p.executableURL = URL(fileURLWithPath: a[2]); p.arguments = Array(a[3...])
var e = ProcessInfo.processInfo.environment; e["DYLD_INSERT_LIBRARIES"] = URL(fileURLWithPath: CommandLine.arguments[0]).deletingLastPathComponent().path + "/quiet.dylib"; p.environment = e
try! p.run(); let pid = p.processIdentifier; let end = Date().addingTimeInterval(Double(a[1])!)
func stop(_ why: String) -> Never { kill(pid, SIGKILL); FileHandle.standardError.write("СТОРОЖ: \(why)\n".data(using: .utf8)!); exit(3) }
while p.isRunning {
	for w in (CGWindowListCopyWindowInfo([.optionOnScreenOnly], kCGNullWindowID) as? [[String: Any]]) ?? [] where (w["kCGWindowOwnerPID"] as? Int32) == pid { stop("на экране окно \(w["kCGWindowBounds"] ?? "")") }
	if NSWorkspace.shared.frontmostApplication?.processIdentifier == pid { stop("вышла вперёд") }
	if Date() > end { stop("вышло время") }
	RunLoop.current.run(until: Date().addingTimeInterval(0.03))
}
print("СТОРОЖ: окон не было, код \(p.terminationStatus)")

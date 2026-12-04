// Draws the app's icon (a curve on axes, with the point the lesson is at) and writes a 1024 px PNG.
//   swift app/make-icon.swift app/icon.png
// The picture is kept in the repo (app/icon.png) and the installer only cuts it to size: run this after
// changing the drawing, and commit the picture with it.
import AppKit

let size = 1024
let out = CommandLine.arguments.count > 1 ? CommandLine.arguments[1] : "icon-1024.png"

func color(_ hex: UInt32, _ alpha: CGFloat = 1) -> CGColor {
    CGColor(srgbRed: CGFloat((hex >> 16) & 0xff) / 255, green: CGFloat((hex >> 8) & 0xff) / 255, blue: CGFloat(hex & 0xff) / 255, alpha: alpha)
}

let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: size, pixelsHigh: size, bitsPerSample: 8, samplesPerPixel: 4,
                           hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
let context = NSGraphicsContext(bitmapImageRep: rep)!
NSGraphicsContext.current = context
let g = context.cgContext

// The rounded square every Mac icon sits in: deep navy, a little lighter at the top.
let body = CGRect(x: 100, y: 100, width: 824, height: 824)
g.addPath(CGPath(roundedRect: body, cornerWidth: 186, cornerHeight: 186, transform: nil))
g.clip()
let ground = CGGradient(colorsSpace: CGColorSpaceCreateDeviceRGB(), colors: [color(0x0c2c4b), color(0x031222)] as CFArray, locations: [0, 1])!
g.drawLinearGradient(ground, start: CGPoint(x: 512, y: 924), end: CGPoint(x: 512, y: 100), options: [])

g.setLineCap(.round)
g.setLineJoin(.round)

// A faint grid, as on the stage.
g.setStrokeColor(color(0x2a6b78, 0.35))
g.setLineWidth(6)
for k in 1...3 {
    let v = 250 + CGFloat(k) * 150
    g.move(to: CGPoint(x: 250, y: v)); g.addLine(to: CGPoint(x: 800, y: v))
    g.move(to: CGPoint(x: v, y: 250)); g.addLine(to: CGPoint(x: v, y: 790))
}
g.strokePath()

// The axes, in cream.
g.setStrokeColor(color(0xf6dcac))
g.setLineWidth(30)
g.move(to: CGPoint(x: 250, y: 800))
g.addLine(to: CGPoint(x: 250, y: 250))
g.addLine(to: CGPoint(x: 810, y: 250))
g.strokePath()

// The curve the lesson is about, in amber: y = x squared, from the origin up.
func at(_ t: CGFloat) -> CGPoint { CGPoint(x: 250 + 520 * t, y: 250 + 500 * t * t) }
g.setStrokeColor(color(0xfaa968))
g.setLineWidth(40)
g.move(to: at(0))
for i in 1...60 { g.addLine(to: at(CGFloat(i) / 60)) }
g.strokePath()

// The tangent at the point being talked about, in teal, and the point itself.
let t: CGFloat = 0.62, p = at(t), slope = (500 * 2 * t) / 520, reach: CGFloat = 170
g.setStrokeColor(color(0x8cbfb8))
g.setLineWidth(22)
g.move(to: CGPoint(x: p.x - reach, y: p.y - reach * slope))
g.addLine(to: CGPoint(x: p.x + reach, y: p.y + reach * slope))
g.strokePath()
g.setFillColor(color(0x031222))
g.fillEllipse(in: CGRect(x: p.x - 46, y: p.y - 46, width: 92, height: 92))
g.setFillColor(color(0xf6dcac))
g.fillEllipse(in: CGRect(x: p.x - 32, y: p.y - 32, width: 64, height: 64))

NSGraphicsContext.current = nil
try! rep.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: out))

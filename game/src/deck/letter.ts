// The film's workshop alphabet from src/kit_font.inl, with the implicit
// straight segments after quadratic curves expanded for SVG paths.
const alphabet:Record<string,[number,string]> = {
  " ":[36,""],
  "A":[69,"M0 0L31 100L38 100L69 0M11 32L58 32"],
  "B":[63,"M0 0L0 100L39 100Q60 100 60 80L60 73Q60 53 39 53L0 53M39 53Q63 53 63 32L63 21Q63 0 40 0L0 0"],
  "C":[61,"M61 78Q60 100 37 100L25 100Q0 100 0 74L0 26Q0 0 25 0L38 0Q60 0 61 22"],
  "D":[65,"M0 0L0 100L32 100Q65 100 65 66L65 34Q65 0 32 0Z"],
  "E":[56,"M56 100L0 100L0 0L56 0M0 52L47 52"],
  "F":[55,"M55 100L0 100L0 0M0 53L45 53"],
  "G":[65,"M63 79Q61 100 40 100L26 100Q0 100 0 74L0 26Q0 0 26 0L40 0Q65 0 65 25L65 46L38 46"],
  "H":[63,"M0 0L0 100M63 100L63 0M0 52L63 52"],
  "I":[28,"M0 100L28 100M14 100L14 0M0 0L28 0"],
  "J":[52,"M52 100L52 24Q52 0 29 0L21 0Q0 0 0 21"],
  "K":[63,"M0 0L0 100M62 100L0 34M26 61L63 0"],
  "L":[54,"M0 100L0 0L54 0"],
  "M":[80,"M0 0L0 100L4 100L40 27L76 100L80 100L80 0"],
  "N":[66,"M0 0L0 100L3 100L63 0L66 0L66 100"],
  "O":[66,"M27 100L39 100Q66 100 66 72L66 28Q66 0 39 0L27 0Q0 0 0 28L0 72Q0 100 27 100Z"],
  "P":[60,"M0 0L0 100L38 100Q60 100 60 79L60 67Q60 45 38 45L0 45"],
  "Q":[68,"M27 100L39 100Q66 100 66 72L66 28Q66 0 39 0L27 0Q0 0 0 28L0 72Q0 100 27 100ZM41 25L68 -4"],
  "R":[62,"M0 0L0 100L37 100Q60 100 60 79L60 70Q60 48 37 48L0 48M33 48L62 0"],
  "S":[61,"M59 80Q58 100 37 100L23 100Q1 100 1 80L1 74Q1 59 20 55L43 49Q61 45 61 27L61 21Q61 0 37 0L24 0Q1 0 0 22"],
  "T":[66,"M0 100L66 100M33 100L33 0"],
  "U":[63,"M0 100L0 25Q0 0 25 0L38 0Q63 0 63 25L63 100"],
  "V":[68,"M0 100L31 0L37 0L68 100"],
  "W":[91,"M0 100L18 0L22 0L45 78L46 78L69 0L73 0L91 100"],
  "X":[62,"M0 100L62 0M0 0L62 100"],
  "Y":[66,"M0 100L33 49L66 100M33 49L33 0"],
  "Z":[60,"M0 100L60 100L60 96L0 4L0 0L60 0"],
  "0":[57,"M24 100L33 100Q57 100 57 75L57 25Q57 0 33 0L24 0Q0 0 0 25L0 75Q0 100 24 100ZM1 19L56 81"],
  "1":[57,"M6 77L31 100L31 0M7 0L55 0"],
  "2":[57,"M0 77Q0 100 24 100L33 100Q57 100 57 78L57 73Q57 62 44 50L9 18Q0 10 0 0L57 0"],
  "3":[57,"M1 81Q2 100 23 100L33 100Q55 100 55 80L55 73Q55 52 34 52L19 52M34 52Q57 52 57 31L57 22Q57 0 34 0L23 0Q1 0 0 21"],
  "4":[57,"M44 0L44 100L39 100L0 35L0 29L57 29"],
  "5":[57,"M54 100L5 100L2 55L5 55Q10 61 22 61L34 61Q57 61 57 38L57 23Q57 0 34 0L23 0Q1 0 0 21"],
  "6":[57,"M55 83Q53 100 34 100L25 100Q0 100 0 71L0 24Q0 0 23 0L34 0Q57 0 57 24L57 35Q57 57 34 57L24 57Q0 57 0 35"],
  "7":[57,"M0 100L57 100L57 94L20 0"],
  "8":[57,"M24 52Q2 52 2 73L2 80Q2 100 24 100L33 100Q55 100 55 80L55 73Q55 52 33 52L24 52Q0 52 0 30L0 22Q0 0 24 0L33 0Q57 0 57 22L57 30Q57 52 33 52"],
  "9":[57,"M2 17Q4 0 23 0L32 0Q57 0 57 29L57 76Q57 100 34 100L23 100Q0 100 0 76L0 65Q0 43 23 43L33 43Q57 43 57 65"],
  "-":[38,"M0 45L38 45"],
  "+":[52,"M0 45L52 45M26 71L26 19"],
  "/":[46,"M0 -4L46 104"],
  "!":[0,"M0 100L0 26M0 1L0 0"],
  ".":[0,"M0 0L0 2"],
  ",":[9,"M9 3L9 -6L0 -19"],
  ":":[0,"M0 70L0 68M0 2L0 0"],
  "·":[0,"M0 48L0 50"],
  "°":[29,"M14 100Q29 100 29 84Q29 69 14 69Q0 69 0 84Q0 100 14 100Z"],
  "<":[44,"M44 81L0 48L44 15"],
  ">":[44,"M0 81L44 48L0 15"],
}

export type Ink = CanvasRenderingContext2D
const pens = new Map<string,Path2D>()
const gap = .18
const tracking = .91
function advance(key:string) {
  const width = alphabet[key][0]
  return key === ' ' ? .36 : .16+width*.01*tracking
}

/** x is the tab stop, y the centre of the cap line. Limit fits the legend to the plate. */
export function type(
  pen:Ink, label:string, x:number, y:number, height:number, color:string, limit:number,
  align:'left'|'right'|'center'='center', weight=.168
) {
  let units=-gap
  for (const key of label) units+=advance(key)+gap
  const width=Math.min(units*height,limit)
  const left=x-(align==='right'?width:align==='center'?width*.5:0)
  pen.save()
  pen.translate(left,y)
  pen.scale(width/units,height)
  pen.lineJoin='round'
  pen.lineCap='round'
  pen.strokeStyle=color
  pen.lineWidth=weight
  for(const key of label) {
    if(key!==' ') {
      let path=pens.get(key)
      if(!path) {
        path=new Path2D()
        path.addPath(new Path2D(alphabet[key][1]),new DOMMatrix([tracking*.01,0,0,-.0084,.08,.42]))
        pens.set(key,path)
      }
      pen.stroke(path)
    }
    pen.translate(advance(key)+gap,0)
  }
  pen.restore()
}

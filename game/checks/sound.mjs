// Attach MediaRecorder only to the existing game's stereo mix. The recording
// is held by a Playwright JSHandle. No DOM, game or input state is written.
import {execFile} from 'node:child_process'
import {promisify} from 'node:util'
import {join} from 'node:path'
import {writeFile} from 'node:fs/promises'

const command=promisify(execFile)
const ffmpeg=process.env.FFMPEG || 'ffmpeg'
const ffprobe=process.env.FFPROBE || 'ffprobe'
async function probe(file) {
  const {stdout}=await command(ffprobe,[
    '-v','error','-show_entries',
    'stream=index,codec_type,codec_name,width,height,sample_rate,channels,start_time:format=duration:format_tags=creation_time',
    '-of','json',file
  ],{timeout:12000})
  return JSON.parse(stdout)
}

// In WebM, stream.start_time can be the container origin even for a track
// delayed by many seconds. Read both packet timelines from the mux itself.
async function timelines(file) {
  const {stdout}=await command(ffprobe,[
    '-v','error','-show_entries','packet=stream_index,pts_time,duration_time','-of','csv=p=0',file
  ],{timeout:30000,maxBuffer:16*1024*1024})
  const tracks=new Map()
  for (const line of stdout.trim().split('\n')) {
    const [index,pts,length]=line.split(',').map(Number)
    if (!Number.isInteger(index) || !Number.isFinite(pts) || !(length>0)) continue
    const t=tracks.get(index) ?? {first:pts,count:0,gap:0}
    if (t.count) t.gap=Math.max(t.gap,Math.abs(pts-t.end))
    t.count++
    t.last=pts
    t.end=pts+length
    tracks.set(index,t)
  }
  return tracks
}

export async function recordMix(log) {
  log.mix = await log.page.evaluateHandle(()=>{
    const stream=window.tap?.()
    const tracks=stream?.getAudioTracks()
    if (!tracks?.length || tracks.some(t=>t.readyState!=='live')) throw Error('No live mix at window.tap()')
    const rec=new MediaRecorder(stream,{mimeType:'audio/webm;codecs=opus',audioBitsPerSecond:160000})
    const packets=[]
    rec.ondataavailable=e=>{if(e.data?.size) packets.push(e.data)}
    const at=Date.now()
    rec.start(1000)
    return {rec,packets,at}
  })
}

export async function closeMix(log) {
  const result=await log.mix.evaluate(async ({rec,packets,at})=>{
    const stopped=Date.now()
    await new Promise((done,reject)=>{
      rec.onstop=done
      rec.onerror=reject
      rec.stop()
    })
    const blob=new Blob(packets,{type:rec.mimeType})
    const data=await new Promise((done,reject)=>{
      const reader=new FileReader()
      reader.onload=()=>done(reader.result.split(',')[1])
      reader.onerror=reject
      reader.readAsDataURL(blob)
    })
    return {data,bytes:blob.size,at,stopped}
  })
  await log.mix.dispose()
  const {data,...info}=result
  await writeFile(join(log.dir,'stereo.webm'),Buffer.from(data,'base64'))
  log.report.audio=info
}

// Playwright 1.66 embeds its UTC capture origin in each WebM. Align clocks at
// that boundary and remux without re-encoding the video or audio samples.
export async function joinMix(log,video,output) {
  const audio=join(log.dir,'stereo.webm')
  const info=await probe(video)
  const origin=Date.parse(info.format.tags?.creation_time)
  const delay=(log.report.audio.at-origin)/1000
  const duration=(log.report.audio.stopped-log.report.audio.at)/1000
  if (!Number.isFinite(origin) || delay<0 || Math.abs(delay+duration-Number(info.format.duration))>3)
    throw Error('No consistent A/V timing origin: '+JSON.stringify({info,delay,duration}))
  const {stderr}=await command(ffmpeg,['-hide_banner','-nostdin','-i',audio,'-af','volumedetect',
    '-f','null','-'],{timeout:45000})
  const mean=Number(stderr.match(/mean_volume: ([-\d.]+) dB/)?.[1])
  const peak=Number(stderr.match(/max_volume: ([-\d.]+) dB/)?.[1])
  await command(ffmpeg,['-nostdin','-loglevel','error','-y','-i',video,'-itsoffset',delay.toFixed(3),
    '-i',audio,'-map','0:v:0','-map','1:a:0','-c','copy',output],{timeout:45000})
  const final=await probe(output)
  const pic=final.streams.find(t=>t.codec_type==='video')
  const mix=final.streams.find(t=>t.codec_type==='audio')
  const tracks=await timelines(output)
  const frames=tracks.get(pic?.index)
  const packets=tracks.get(mix?.index)
  const pictureDuration=Number(info.format.duration)
  log.assert('recorded-video',pic?.width===1280 && pic?.height===720 &&
      Math.abs(frames?.first)<.1 && Math.abs(frames?.end-pictureDuration)<.1,
    {pic,framesOnTape:frames,duration:final.format.duration})
  // The menu precedes the audio tap. Chrome closes its video capture a
  // little after MediaRecorder stops, so compare both ends with the tap's
  // own wall clock, measured from the start of the picture.
  const startError=packets?.first-frames.first-delay
  const endError=packets?.end-frames.first-delay-duration
  log.assert('recorded-sound',mix?.channels===2 && mean>-72 && peak>-48 &&
      Math.abs(startError)<.2 && Math.abs(endError)<.2 && packets.gap<.2,
    {origin,delay,duration,mix,mean,peak,packets,startError,endError})
}

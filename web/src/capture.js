// Save from inside the render callback, before the compositor releases the
// WebGPU swap-chain texture. No readback on normal interactive frames.
function download(blob,suffix) {
  if(!blob)return;
  const link=document.createElement('a');
  link.download='The-Pearl-'+new Date().toISOString().replace(/[:.]/g,'-')+'.'+suffix;
  link.href=URL.createObjectURL(blob);
  link.click();
  setTimeout(()=>URL.revokeObjectURL(link.href),30000);
}
export class Capture {
  constructor(canvas,audio,notify) {
    this.canvas=canvas;this.audio=audio;this.notify=notify;
    this.supportsVideo=!!(globalThis.MediaRecorder&&canvas.captureStream);
  }
  frame() {
    if(!this.still) return;
    this.still=false;
    this.canvas.toBlob(b=>{
      if(b)download(b,'png');
      else this.notify('Could not save this frame');
    },'image/png');
  }
  video() {
    if(this.recording) {this.stop();return false;}
    if(!this.supportsVideo){this.notify('Video capture unavailable');return false;}
    try {
      const stream=this.canvas.captureStream(30);
      for(const track of this.audio.capture?.stream.getAudioTracks()||[]) stream.addTrack(track);
      const preferred=['video/webm;codecs=vp9,opus','video/webm;codecs=vp8,opus','video/mp4','video/webm']
        .find(type=>MediaRecorder.isTypeSupported(type));
      const parts=[];
      const rec=new MediaRecorder(stream,{...(preferred?{mimeType:preferred}:{}),videoBitsPerSecond:14_000_000});
      rec.ondataavailable=e=>{if(e.data.size)parts.push(e.data);};
      rec.onstop=()=>{
        for(const track of stream.getVideoTracks())track.stop();
        if(parts.length)download(new Blob(parts,{type:rec.mimeType}),rec.mimeType.startsWith('video/mp4')?'mp4':'webm');
        if(this.recording===rec) this.recording=null;
      };
      rec.onerror=()=>this.notify('Could not record this drive');
      rec.start(1000);
      this.recording=rec;
      return true;
    } catch(error) {
      this.notify('Video capture unavailable');
      return false;
    }
  }
  pause() {if(this.recording?.state==='recording')this.recording.pause();}
  resume() {if(this.recording?.state==='paused')this.recording.resume();}
  stop() {
    if(this.recording && this.recording.state!=='inactive')this.recording.stop();
    this.recording=null;
  }
}

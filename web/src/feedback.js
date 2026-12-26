// The CPU never waits for a counter. A pending readback skips the next
// query. The entire reflection pass can be omitted on land after one sample.
export class Feedback {
  static async create(device,source) {
    const module=device.createShaderModule({label:'Visible water coverage',code:source});
    const pipeline=await device.createComputePipelineAsync({label:'Visible water',layout:'auto',
      compute:{module,entryPoint:'check'}});
    return new Feedback(device,pipeline);
  }
  constructor(device,pipeline) {
    this.device=device;
    this.pipeline=pipeline;
    this.water=device.createBuffer({label:'Visible water count',size:4,
      usage:GPUBufferUsage.STORAGE|GPUBufferUsage.COPY_DST|GPUBufferUsage.COPY_SRC});
    if(device.features.has('timestamp-query')) {
      this.times=device.createQuerySet({label:'Frame duration',type:'timestamp',count:2});
      this.result=device.createBuffer({label:'Resolved frame time',size:16,
        usage:GPUBufferUsage.QUERY_RESOLVE|GPUBufferUsage.COPY_SRC});
    }
    this.read=device.createBuffer({label:'Asynchronous counters',size:24,
      usage:GPUBufferUsage.MAP_READ|GPUBufferUsage.COPY_DST});
    this.revision=0;
    this.reset();
  }
  reset() {this.revision++;this.visible=true;this.last=-99;}
  bind(views) {
    this.group=this.device.createBindGroup({label:'Coastline visibility inputs',
      layout:this.pipeline.getBindGroupLayout(0),
      entries:[views.paint,views.depth,{buffer:this.water}].map((resource,binding)=>({binding,resource}))});
  }
  begin(frame,quality) {
    this.first=true;
    this.wet=quality>0;
    this.sample=!this.pending && (this.wet||this.times) && frame-this.last>=8;
    if(this.sample) this.last=frame;
  }
  stamp(final=false) {
    if(!this.sample||!this.times||!this.first&&!final) return undefined;
    this.first=false;
    return final?{querySet:this.times,endOfPassWriteIndex:1}:{querySet:this.times,beginningOfPassWriteIndex:0};
  }
  resolve(encoder) {
    if(!this.sample)return;
    if(this.wet) {
      encoder.clearBuffer(this.water);
      const pass=encoder.beginComputePass({label:'Can water be seen?'});
      pass.setPipeline(this.pipeline);
      pass.setBindGroup(0,this.group);
      pass.dispatchWorkgroups(8,6);
      pass.end();
      encoder.copyBufferToBuffer(this.water,0,this.read,16,4);
    }
    if(this.times) {
      encoder.resolveQuerySet(this.times,0,2,this.result,0);
      encoder.copyBufferToBuffer(this.result,0,this.read,0,16);
    }
  }
  submitted() {
    if(!this.sample)return;
    const rev=this.revision,wet=this.wet;
    this.pending=true;
    this.read.mapAsync(GPUMapMode.READ).then(()=>{
      const bytes=this.read.getMappedRange();
      try {
        if(rev===this.revision) {
          if(wet)this.visible=new Uint32Array(bytes,16,1)[0]>0;
          if(this.times) {
            const t=new BigUint64Array(bytes,0,2);
            if(t[1]>t[0]) this.ms=Number(t[1]-t[0])/1e6;
          }
        }
      } finally {this.read.unmap();}
    }).catch(()=>{}).finally(()=>{this.pending=false;});
  }
}

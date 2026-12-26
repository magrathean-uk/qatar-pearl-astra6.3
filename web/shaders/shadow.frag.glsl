in vec2 uv;
flat in int material;
uniform sampler2DArray sheets;
void main() {
    if(material==Leaves && uv.x>=2. && uv.x<=3. &&
       texture(sheets,vec3(uv-vec2(2,0),0)).a<.37) discard;
}

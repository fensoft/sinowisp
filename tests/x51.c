#include <assert.h>
#include <string.h>
#include "../src/smk/lamp.h"
static unsigned blanks;
void lamp_blank_scan(void) { ++blanks; }
const uint16_t keymaps[1][6][18] = {{{41},[5]={[17]=79}}};
int main(void) {
    lamp_reset();
    assert(!lamp_host && lamp_get(8)==23 && lamp_buf[1]==87);
    for(int i=0;i<87;i++){
        assert(lamp_get(10)==29 && lamp_buf[1]==i);
        if(!i) assert(lamp_buf[28]==41);
        if(i==86) assert(lamp_buf[28]==79);
    }
    assert(lamp_get(10)==29 && !lamp_buf[1]);
    assert(!lamp_begin(11,50) && !lamp_begin(9,259));
    uint8_t control[]={13,0}, range[]={12,0,0,0,86,0,255,0,0,255};
    assert(lamp_begin(13,2) && lamp_chunk(control,2)==1 && lamp_host);
    assert(lamp_begin(12,10) && lamp_chunk(range,8)==0 && lamp_chunk(range+8,2)==1);
    assert(!lamp_rgb[0][0][0]);
    uint8_t multi[51]={11,1,1,86};
    multi[20]=multi[22]=255;
    assert(lamp_begin(11,51));
    for(int i=0;i<48;i+=8) assert(!lamp_chunk(multi+i,8));
    assert(lamp_chunk(multi+48,3)==1);
    assert(lamp_pending);
    lamp_publish();
    assert(lamp_rgb[0][0][0]==255 && lamp_rgb[5][17][1]==255);
    multi[3]=87;
    assert(lamp_begin(11,51) && lamp_chunk(multi,7)==-1);
    assert(lamp_begin(9,3) && lamp_chunk(multi,3)==-1);
    assert(lamp_begin(11,51));
    for(int i=0;i<48;i+=8) assert(!lamp_chunk(multi+i,8));
    assert(lamp_chunk(multi+48,3)==-1);
    range[1]=1;
    range[9]=128;
    blanks=0;
    assert(lamp_begin(12,10) && !lamp_chunk(range,8) && !blanks);
    assert(lamp_chunk(range+8,2)==1 && blanks==1);
    assert(lamp_rgb[0][0][0]==128 && lamp_rgb[5][17][0]==128);
    range[4]=87;
    assert(lamp_begin(12,10) && !lamp_chunk(range,8) && lamp_chunk(range+8,2)==-1);
    assert(blanks==1);
    blanks=0;
    for (int base=0; base<87; base+=8) {
        multi[1]=base==80 ? 7 : 8;
        multi[2]=base==80;
        for (int i=0; i<multi[1]; ++i) {
            multi[3+2*i]=base+i;
            multi[19+4*i]=base+i+1;
            multi[22+4*i]=255;
        }
        assert(lamp_begin(11,51));
        for(int i=0;i<48;i+=8) assert(!lamp_chunk(multi+i,8));
        assert(lamp_chunk(multi+48,3)==1);
        assert(!blanks && lamp_pending==(base==80));
        assert(lamp_rgb[0][0][0]==128);
        lamp_publish();
    }
    assert(!lamp_pending && lamp_rgb[0][0][0]==1 && lamp_rgb[5][17][0]==87);
    control[1]=1;
    assert(lamp_begin(13,2) && lamp_chunk(control,2)==1 && !lamp_host);
}

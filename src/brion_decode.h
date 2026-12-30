/* Big-endian offsets. Each delta references only its group's independent key. */
enum { BN_SLOT=20480, BN_PIN=121824, BN_PACK=460216, BN_BODY=512+128*12 };
static unsigned brion_offset(const unsigned char *f)
{
    return (unsigned)f[0]<<24 | (unsigned)f[1]<<16 | f[2]<<8 | f[3];
}
static int brion_decode(const unsigned char *bank,int pose,unsigned char *out,const unsigned char *key)
{
    const unsigned char *f=bank+512+12*pose;
    unsigned n=f[4]*f[5],i=0,j=BN_BODY+brion_offset(f);
    unsigned end=pose==127?BN_PACK:BN_BODY+brion_offset(f+12);
    if(!n || n>BN_SLOT || j<BN_BODY || end>BN_PACK)return 0;
    while(j<end){
        unsigned code=bank[j++],count=code<128?code+1:code-124;
        if(count>n-i)return 0;
        if(code<128){
            if(count>end-j)return 0;
            memcpy(out+i,bank+j,count);
            i+=count;j+=count;
        }else{
            if(end-j<2)return 0;
            unsigned addr=bank[j]*256+bank[j+1];
            j+=2;
            if(addr>=32768){
                addr-=32768;
                if(!key || addr+count>BN_SLOT)return 0;
                memcpy(out+i,key+addr,count);
                i+=count;
            }else{
                if(addr>=i)return 0;
                while(count--)out[i++]=out[addr++];
            }
        }
    }
    return i==n;
}

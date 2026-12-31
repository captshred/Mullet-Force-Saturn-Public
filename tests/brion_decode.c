#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "brion_decode.h"
static unsigned char bank[BN_PACK],pin[BN_BODY+BN_PIN],key[BN_SLOT],out[BN_SLOT];
int main(void)
{
    FILE *f=fopen("assets/casino/BRION.BIN","rb");
    assert(f && fread(bank,1,sizeof bank,f)==sizeof bank && fgetc(f)==EOF);
    fclose(f);
    f=fopen("assets/casino/BRPIN.BIN","rb");
    assert(f && fread(pin,1,sizeof pin,f)==sizeof pin && fgetc(f)==EOF);
    fclose(f);
    assert(!memcmp(pin,bank,BN_BODY));
    unsigned next=0;
    for(int i=0;i<123;i++){
        const unsigned char *entry=bank+512+i*12;
        unsigned n=entry[4]*entry[5],base=entry[8];
        assert(n<=BN_SLOT && n && !(entry[4]%8));
        if(i<23){
            assert(next==brion_offset(entry) && next+n<=BN_PIN);
            memcpy(out,pin+BN_BODY+next,n);
            next+=(n+31)&~31;
        }else{
            assert(base>=23 && base<=(unsigned)i);
            assert(brion_decode(bank,base,key,NULL));
            assert(brion_decode(bank,i,out,key));
        }
        assert(fwrite(out,1,n,stdout)==n);
    }
    assert(next==BN_PIN);
    return 0;
}

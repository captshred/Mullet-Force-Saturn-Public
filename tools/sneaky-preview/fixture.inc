/* Isolated Sega 2.10 command stream. No SH2, boot image or filesystem. */
void retro_sneaky(unsigned char *ram, int frames)
{
    int i,f,peak=0;
    M68KInit(3);
    ScspInit(0);
    ScspWriteWord(0x400,0x200);
    for(i=0;i<0x80000;i++)SoundRamWriteByte(i,ram[i]);
    M68KStart();
    for(f=0;f<frames;f++){
        video_frame=f;
        if(f==15)SoundRamWriteWord(0x700,0x0800);
        if(f==30){
            SoundRamWriteLong(0x710,0x0c000000);
            SoundRamWriteLong(0x720,0x82000f00);
            SoundRamWriteLong(0x730,0x0500006c);
            SoundRamWriteLong(0x740,0x01000001);
            SoundRamWriteWord(0x744,0x0008);
        }
#ifdef HEAVY_TEST
        if(f>40 && f%34==0){
            /* Two simultaneous player impacts at production priority. */
            for(int j=0;j<2;j++){
                int cmd=0x700+32*j;
                SoundRamWriteLong(cmd,0x05000570+(j<<8));
                SoundRamWriteLong(cmd+16,0x01000500+(j<<8));
                SoundRamWriteWord(cmd+20,0x061f);
            }
        }
#endif
        for(i=0;i<263;i++){
            ScspExec();
            M68KExec(716+(i%5==0));
        }
        int keyed=0;
        for(i=0;i<32;i++)keyed+=scsp.slot[i].key;
        if(keyed>peak)peak=keyed;
        if(f%600==40)fprintf(stderr,"frame %d pc %x cmds %x %x status %x\n",f,M68K->GetPC(),SoundRamReadWord(0x700),SoundRamReadWord(0x740),SoundRamReadWord(0x780));
    }
    fprintf(stderr,"Peak keyed %d\n",peak);
}

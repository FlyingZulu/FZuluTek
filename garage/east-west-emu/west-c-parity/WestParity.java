package com.flyingzulu.zulutek;
import java.io.*;
/* Original DSP classes compiled unchanged; only constant for Android shell. */
final class GarageAudio { static final int RATE=48000; }
public class WestParity {
 public static void main(String[] args)throws Exception {
  short[] a=new short[4096],b=new short[2048],out=new short[256]; float[] east=new float[256];
  for(int i=0;i<a.length;i++)a[i]=(short)((i*97%24000)-12000);
  for(int i=0;i<b.length;i++)b[i]=(short)((i*61%20000)-10000);
  for(int i=0;i<east.length;i++)east[i]=(i%31-15)/16f;
  WestCapture.Sample sa=new WestCapture.Sample(a,24000),sb=new WestCapture.Sample(b,12000);
  try(DataOutputStream f=new DataOutputStream(new BufferedOutputStream(new FileOutputStream(args[0])))){
    for(int test=0;test<12;test++){
      WestVoice v=new WestVoice();
      for(int block=0;block<240;block++){
        int mode=test<4?test: test==4?0:test==5?1:test==6||test==7||test==8?2:test==9||test==10?3:block<80?0:block<160?1:2;
        int note=block<100?60:block<140?67:block<200?60:-1;
        boolean pc=test==3||test==4||test==5||test==6||test==9||test==10;
        boolean pm=test==6||test==7, em=test==8;
        boolean direct=test==4||test==6||test==10, rev=test==9||test==10;
        v.render(out,note,block<120?.25f:.60f,.5f,mode,.3f,2f,.4f,.1f,test%3,test%2==1,test%3,4f,pc?sa:null,block<120?.2f:.5f,60,.2f,1f,pm?sb:null,em?east:null,.7f,1f,direct,test==6,rev,test==7,test==11?260:70);
        for(short x:out)f.writeShort(Short.reverseBytes(x));
      }
    }
  }
 }
}

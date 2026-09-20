// -[DLWTailscaleSocket appendHTTP2ResponseData:forStream:] @ 0x100134790
void __cdecl -[DLWTailscaleSocket appendHTTP2ResponseData:forStream:](
        DLWTailscaleSocket *self,
        SEL a2,
        id a3,
        $B749BFEE43C7FDF5DE44FCEFD44C3428 *a4)
{
  id v6; // x0
  void *v7; // x20

  v6 = objc_retain(a3);
  v7 = v6;
  if ( a4 )
  {
    if ( objc_msgSend(v6, "length") )
    {
      objc_msgSend(a4->var3, "appendData:", v7);
      if ( a4->var0 == 2 )
        -[DLWTailscaleSocket processMapResponseBodyForStream:final:](
          self,
          "processMapResponseBodyForStream:final:",
          a4,
          0);
    }
  }
  objc_release(v7);
}

// -[DLWTailscaleSocket preferredDERPRegionWithNetmap:] @ 0x10013ae38
unsigned __int16 __cdecl -[DLWTailscaleSocket preferredDERPRegionWithNetmap:](
        DLWTailscaleSocket *self,
        SEL a2,
        const $49CAC6AA9F3CBD25D844FF5F21500FCD *a3)
{
  __int64 v3; // x10
  $2B0BB7D6F27AE8530D25FC13F6D2AF21 *var3; // x8
  __int64 var4; // x9
  int v6; // w0
  __int64 v7; // x13
  bool *p_var3; // x14

  v3 = 0;
  var3 = a3->var3;
  var4 = (unsigned int)a3->var4;
LABEL_2:
  while ( (int)var4 < 1 )
  {
    if ( ++v3 == 9 )
    {
      LOWORD(v6) = 0;
      return v6;
    }
  }
  v6 = word_10055F854[v3];
  v7 = (unsigned int)a3->var4;
  p_var3 = &a3->var3[0].var3;
  while ( *((unsigned __int16 *)p_var3 - 37) != v6 || *p_var3 )
  {
    p_var3 += 1408;
    if ( !--v7 )
    {
      if ( ++v3 != 9 )
        goto LABEL_2;
      LOWORD(v6) = 0;
      while ( var3->var3 )
      {
        ++var3;
        if ( !--var4 )
          return v6;
      }
      LOWORD(v6) = var3->var0;
      return v6;
    }
  }
  return v6;
}

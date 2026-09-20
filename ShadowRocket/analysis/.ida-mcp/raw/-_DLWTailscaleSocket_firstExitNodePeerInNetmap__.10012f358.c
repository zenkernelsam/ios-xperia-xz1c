// -[DLWTailscaleSocket firstExitNodePeerInNetmap:] @ 0x10012f358
const $69DBF73A454DE97B11931B7142F05D42 *__cdecl -[DLWTailscaleSocket firstExitNodePeerInNetmap:](
        DLWTailscaleSocket *self,
        SEL a2,
        const $49CAC6AA9F3CBD25D844FF5F21500FCD *a3)
{
  __int64 var2; // x8

  if ( !a3 )
    return 0;
  var2 = (unsigned int)a3->var2;
  if ( (int)var2 < 1 )
    return 0;
  while ( !a3->var1[0].var19 || !a3->var1[0].var1[0] )
  {
    a3 = (const $49CAC6AA9F3CBD25D844FF5F21500FCD *)((char *)a3 + 976);
    if ( !--var2 )
      return 0;
  }
  return a3->var1;
}

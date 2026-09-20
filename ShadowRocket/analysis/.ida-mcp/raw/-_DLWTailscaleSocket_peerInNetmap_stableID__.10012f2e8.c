// -[DLWTailscaleSocket peerInNetmap:stableID:] @ 0x10012f2e8
const $69DBF73A454DE97B11931B7142F05D42 *__cdecl -[DLWTailscaleSocket peerInNetmap:stableID:](
        DLWTailscaleSocket *self,
        SEL a2,
        const $49CAC6AA9F3CBD25D844FF5F21500FCD *a3,
        const char *a4)
{
  $69DBF73A454DE97B11931B7142F05D42 *i; // x20
  __int64 var2; // x21

  i = 0;
  if ( a3 && a4 )
  {
    if ( *a4 && (var2 = (unsigned int)a3->var2, (int)var2 >= 1) )
    {
      for ( i = a3->var1; strcmp(i->var1, a4); ++i )
      {
        if ( !--var2 )
          return 0;
      }
    }
    else
    {
      return 0;
    }
  }
  return i;
}

// _OpenSSLFree @ 0x100230aa8
void __fastcall OpenSSLFree(_QWORD *a1, __int64 a2)
{
  if ( a1 )
  {
    OpenSSLClose(a1, a2);
    free(a1);
  }
}

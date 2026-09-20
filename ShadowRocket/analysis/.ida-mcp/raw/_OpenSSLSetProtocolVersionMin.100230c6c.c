// _OpenSSLSetProtocolVersionMin @ 0x100230c6c
__int64 __fastcall OpenSSLSetProtocolVersionMin(_QWORD *a1, __int64 a2)
{
  __int64 v3; // x0

  v3 = sub_100230CA8(a2);
  if ( (unsigned int)sub_100367978(*a1, v3) )
    return 0;
  else
    return 4294957460LL;
}

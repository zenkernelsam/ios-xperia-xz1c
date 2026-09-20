// _nghttp3_get_uvarintlen @ 0x100464088
__int64 __fastcall nghttp3_get_uvarintlen(_BYTE *a1)
{
  return 1LL << (*a1 >> 6);
}

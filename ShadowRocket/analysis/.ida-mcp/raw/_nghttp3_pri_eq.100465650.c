// _nghttp3_pri_eq @ 0x100465650
bool __fastcall nghttp3_pri_eq(__int64 a1, __int64 a2)
{
  return *(_DWORD *)a1 == *(_DWORD *)a2 && *(unsigned __int8 *)(a1 + 4) == *(unsigned __int8 *)(a2 + 4);
}

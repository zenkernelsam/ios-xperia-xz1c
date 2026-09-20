// sub_1000C1680 @ 0x1000c1680
size_t __fastcall sub_1000C1680(__int64 a1, const void *a2, size_t a3)
{
  void *v6; // x0

  *(_QWORD *)(a1 + 32) = 0;
  *(_OWORD *)a1 = 0u;
  *(_OWORD *)(a1 + 16) = 0u;
  *(_DWORD *)a1 = 1;
  v6 = calloc(1u, a3);
  *(_QWORD *)(a1 + 24) = a3;
  *(_QWORD *)(a1 + 32) = v6;
  *(_QWORD *)(a1 + 8) = 0;
  *(_QWORD *)(a1 + 16) = a3;
  if ( a2 )
    memcpy(v6, a2, a3);
  else
    bzero(v6, a3);
  return a3;
}

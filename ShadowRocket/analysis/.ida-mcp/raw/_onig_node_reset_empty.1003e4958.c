// _onig_node_reset_empty @ 0x1003e4958
__int64 __fastcall onig_node_reset_empty(__int64 a1)
{
  sub_1003E4348(a1);
  *(_DWORD *)a1 = 0;
  *(_DWORD *)(a1 + 32) = 0;
  *(_QWORD *)(a1 + 16) = a1 + 36;
  *(_QWORD *)(a1 + 24) = a1 + 36;
  *(_DWORD *)(a1 + 60) = 0;
  return 0;
}

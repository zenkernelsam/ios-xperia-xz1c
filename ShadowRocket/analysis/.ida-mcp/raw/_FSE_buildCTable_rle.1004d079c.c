// _FSE_buildCTable_rle @ 0x1004d079c
__int64 __fastcall FSE_buildCTable_rle(__int64 a1, unsigned int a2)
{
  *(_WORD *)a1 = 0;
  *(_WORD *)(a1 + 2) = a2;
  *(_DWORD *)(a1 + 4) = 0;
  *(_QWORD *)(a1 + 8LL * a2 + 8) = 0;
  return 0;
}

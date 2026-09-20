// _obfs_filladler32 @ 0x1004a0578
__int64 __fastcall obfs_filladler32(unsigned __int8 *a1, int a2)
{
  int v3; // w20
  __int64 result; // x0

  v3 = a2 - 4;
  result = obfs_adler32(a1, a2 - 4);
  *(_DWORD *)&a1[v3] = result;
  return result;
}

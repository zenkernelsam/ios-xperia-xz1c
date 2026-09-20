// _obfs_checkadler32 @ 0x1004a05a4
bool __fastcall obfs_checkadler32(unsigned __int8 *a1, int a2)
{
  return (unsigned int)obfs_adler32(a1, a2 - 4) == *(_DWORD *)&a1[a2 - 4];
}

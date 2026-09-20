// _locfile_retain @ 0x1003d21a0
__int64 __fastcall locfile_retain(__int64 result)
{
  ++*(_DWORD *)(result + 64);
  return result;
}

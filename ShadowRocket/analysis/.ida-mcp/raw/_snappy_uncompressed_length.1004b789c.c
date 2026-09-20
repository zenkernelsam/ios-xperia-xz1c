// _snappy_uncompressed_length @ 0x1004b789c
__int64 __fastcall snappy_uncompressed_length(snappy *a1, __int64 a2, _QWORD *a3, unsigned __int64 *a4)
{
  return (unsigned int)snappy::GetUncompressedLength(a1, a2, a3, a4) ^ 1;
}

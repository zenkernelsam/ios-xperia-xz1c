// +[DLWAmneziaWGJunkManager incrementPacketCounterBy:] @ 0x100154424
void __cdecl +[DLWAmneziaWGJunkManager incrementPacketCounterBy:](id a1, SEL a2, unsigned __int64 a3)
{
  unsigned __int64 v3; // x9

  do
    v3 = __ldaxr((unsigned __int64 *)&qword_100801728);
  while ( __stlxr(v3 + a3, (unsigned __int64 *)&qword_100801728) );
}

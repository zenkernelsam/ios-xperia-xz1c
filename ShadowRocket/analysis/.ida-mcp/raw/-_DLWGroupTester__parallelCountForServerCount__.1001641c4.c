// -[DLWGroupTester _parallelCountForServerCount:] @ 0x1001641c4
unsigned __int64 __cdecl -[DLWGroupTester _parallelCountForServerCount:](
        DLWGroupTester *self,
        SEL a2,
        unsigned __int64 a3)
{
  unsigned __int64 v3; // x8

  v3 = 5;
  if ( a3 > 0x63 )
    v3 = 16;
  if ( a3 <= 0x12B )
    return v3;
  else
    return 24;
}

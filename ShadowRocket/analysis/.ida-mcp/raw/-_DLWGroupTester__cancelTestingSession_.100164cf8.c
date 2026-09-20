// -[DLWGroupTester _cancelTestingSession] @ 0x100164cf8 size=0x3c
void __cdecl -[DLWGroupTester _cancelTestingSession](DLWGroupTester *self, SEL a2)
{
  id v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _prepareCancelTestingSession](self, "_prepareCancelTestingSession"));
  -[DLWGroupTester _disconnectStreams:](self, "_disconnectStreams:", v3);
  objc_release(v3);
}
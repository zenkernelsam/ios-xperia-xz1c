// -[DLWGroupTester _cleanup] @ 0x100164a54
void __cdecl -[DLWGroupTester _cleanup](DLWGroupTester *self, SEL a2)
{
  id v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _prepareCleanup](self, "_prepareCleanup"));
  -[DLWGroupTester _disconnectStreams:](self, "_disconnectStreams:", v3);
  objc_release(v3);
}

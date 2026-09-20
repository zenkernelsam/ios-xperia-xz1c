// -[DLWGroup next] @ 0x10010b424
void __cdecl -[DLWGroup next](DLWGroup *self, SEL a2)
{
  DLWGroupTester *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWGroup tester](self, "tester"));
  -[DLWGroupTester next](v2, "next");
  objc_release(v2);
}

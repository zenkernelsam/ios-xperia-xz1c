// -[DLWPolicyGroup next] @ 0x10005b5fc
void __cdecl -[DLWPolicyGroup next](DLWPolicyGroup *self, SEL a2)
{
  DLWGroupTester *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup tester](self, "tester"));
  -[DLWGroupTester next](v2, "next");
  objc_release(v2);
}

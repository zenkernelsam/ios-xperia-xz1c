// -[DLWPolicyGroup restartTest] @ 0x10005a358
void __cdecl -[DLWPolicyGroup restartTest](DLWPolicyGroup *self, SEL a2)
{
  DLWGroupTester *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup tester](self, "tester"));
  -[DLWGroupTester restartTest](v2, "restartTest");
  objc_release(v2);
}

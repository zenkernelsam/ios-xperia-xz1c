// -[DLWGroup serverId] @ 0x10010b3e0
id __cdecl -[DLWGroup serverId](DLWGroup *self, SEL a2)
{
  DLWGroupTester *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWGroup tester](self, "tester"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester serverId](v2, "serverId"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}

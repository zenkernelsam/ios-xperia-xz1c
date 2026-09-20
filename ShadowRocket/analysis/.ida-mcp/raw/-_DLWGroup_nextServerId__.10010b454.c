// -[DLWGroup nextServerId:] @ 0x10010b454
id __cdecl -[DLWGroup nextServerId:](DLWGroup *self, SEL a2, id a3)
{
  id v4; // x20
  DLWGroupTester *v5; // x19
  id v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWGroup tester](self, "tester"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester nextServerId:](v5, "nextServerId:", v4));
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}

// -[DLWGroupTester initWithGroup:] @ 0x100163be0
DLWGroupTester *__cdecl -[DLWGroupTester initWithGroup:](DLWGroupTester *self, SEL a2, id a3)
{
  id v4; // x19
  DLWGroupTester *v5; // x0
  DLWGroupTester *v6; // x20

  v4 = objc_retain(a3);
  v5 = -[DLWGroupTester init](self, "init");
  v6 = v5;
  if ( v5 )
    objc_storeWeak((id *)&v5->_group, v4);
  objc_release(v4);
  return v6;
}

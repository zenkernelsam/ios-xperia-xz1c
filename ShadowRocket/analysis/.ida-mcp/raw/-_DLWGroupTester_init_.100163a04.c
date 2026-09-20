// -[DLWGroupTester init] @ 0x100163a04
DLWGroupTester *__cdecl -[DLWGroupTester init](DLWGroupTester *self, SEL a2)
{
  __int64 v2; // x1
  DLWGroupTester *v3; // x19
  __int64 v4; // x0
  NSMutableDictionary *times; // x8
  __int64 v6; // x1
  __int64 v7; // x0
  NSMutableArray *items; // x8
  objc_super v10; // [xsp+0h] [xbp-20h] BYREF

  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWGroupTester;
  v3 = -[DLWGroupTester init](&v10, "init");
  if ( v3 )
  {
    v4 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v2);
    times = v3->_times;
    v3->_times = (NSMutableDictionary *)v4;
    objc_release(times);
    v7 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v6);
    items = v3->_items;
    v3->_items = (NSMutableArray *)v7;
    objc_release(items);
    if ( qword_100801768 != -1 )
      sub_100521A38();
    objc_storeStrong((id *)&v3->_queue, (id)qword_100801770);
    v3->_flags = 0;
    v3->_lock._os_unfair_lock_opaque = 0;
  }
  return v3;
}

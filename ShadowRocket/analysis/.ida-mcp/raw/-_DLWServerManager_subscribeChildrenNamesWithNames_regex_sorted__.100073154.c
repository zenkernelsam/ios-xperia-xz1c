// -[DLWServerManager subscribeChildrenNamesWithNames:regex:sorted:] @ 0x100073154
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWServerManager subscribeChildrenNamesWithNames:regex:sorted:](
        DLWServerManager *self,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  _BOOL8 v5; // x21
  id v8; // x19
  id v9; // x20
  id v10; // x0
  void *v11; // x21

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( objc_msgSend(v8, "count") )
    v10 = objc_retainAutoreleasedReturnValue(
            -[DLWServerManager _fastSubscribeChildrenNamesWithNames:regex:sorted:](
              self,
              "_fastSubscribeChildrenNamesWithNames:regex:sorted:",
              v8,
              v9,
              v5));
  else
    v10 = objc_retain(__NSArray0__);
  v11 = v10;
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v11);
}

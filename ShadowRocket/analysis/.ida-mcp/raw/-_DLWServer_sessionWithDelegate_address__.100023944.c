// -[DLWServer sessionWithDelegate:address:] @ 0x100023944 size=0x88
id __cdecl -[DLWServer sessionWithDelegate:address:](DLWServer *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x19
  DLWLowSocket *v8; // x20
  id v9; // x22

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer lowSocket](self, "lowSocket"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket sessionWithDelegate:address:](v8, "sessionWithDelegate:address:", v7, v6));
  objc_release(v6);
  objc_release(v7);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v9);
}
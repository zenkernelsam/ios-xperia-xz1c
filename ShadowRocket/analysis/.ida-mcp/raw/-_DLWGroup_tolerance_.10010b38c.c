// -[DLWGroup tolerance] @ 0x10010b38c
int __cdecl -[DLWGroup tolerance](DLWGroup *self, SEL a2)
{
  DLWGroupManager *v2; // x19
  int v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWGroupManager sharedInstance](&OBJC_CLASS___DLWGroupManager, "sharedInstance"));
  v3 = -[DLWGroupManager tolerance](v2, "tolerance");
  objc_release(v2);
  return v3;
}

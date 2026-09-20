// -[DLWGroupTester _sortUrlTestResultItems] @ 0x100168330
void __cdecl -[DLWGroupTester _sortUrlTestResultItems](DLWGroupTester *self, SEL a2)
{
  NSMutableArray *v3; // x20
  _QWORD v4[5]; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
  v4[0] = _NSConcreteStackBlock;
  v4[1] = 3254779904LL;
  v4[2] = sub_1001683A4;
  v4[3] = &unk_10071CBE8;
  v4[4] = self;
  -[NSMutableArray sortUsingComparator:](v3, "sortUsingComparator:", v4);
  objc_release(v3);
}

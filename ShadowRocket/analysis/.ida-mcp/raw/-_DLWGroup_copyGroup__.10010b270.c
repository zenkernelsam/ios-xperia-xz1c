// -[DLWGroup copyGroup:] @ 0x10010b270
void __cdecl -[DLWGroup copyGroup:](DLWGroup *self, SEL a2, id a3)
{
  void *v4; // x20
  _QWORD v5[5]; // [xsp+8h] [xbp-38h] BYREF

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "toDictionary"));
  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_10010B2E8;
  v5[3] = &unk_100719130;
  v5[4] = self;
  objc_msgSend(v4, "enumerateKeysAndObjectsUsingBlock:", v5);
  objc_release(v4);
}

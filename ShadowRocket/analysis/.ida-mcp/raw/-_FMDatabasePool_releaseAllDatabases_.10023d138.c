// -[FMDatabasePool releaseAllDatabases] @ 0x10023d138
void __cdecl -[FMDatabasePool releaseAllDatabases](FMDatabasePool *self, SEL a2)
{
  _QWORD v2[5]; // [xsp+8h] [xbp-28h] BYREF

  v2[0] = _NSConcreteStackBlock;
  v2[1] = 3254779904LL;
  v2[2] = sub_10023D188;
  v2[3] = &unk_100718448;
  v2[4] = self;
  -[FMDatabasePool executeLocked:](self, "executeLocked:", v2);
}

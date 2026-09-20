// -[DLWNetworkStats dictionary:] @ 0x1000cb3b0
id __cdecl -[DLWNetworkStats dictionary:](DLWNetworkStats *self, SEL a2, bool a3)
{
  void *v5; // x22
  NSMutableDictionary *v6; // x21
  void *v7; // x22
  NSMutableDictionary *v8; // x21
  signed __int64 proxyInPerBytes; // x24
  signed __int64 directInPerBytes; // x25
  signed __int64 proxyOutPerBytes; // x26
  signed __int64 directOutPerBytes; // x27
  NSNumber *v13; // x22
  NSNumber *v14; // x22
  NSNumber *v15; // x22
  signed __int64 successes; // x2
  NSNumber *v17; // x22
  signed __int64 failures; // x2
  NSNumber *v19; // x19
  void *v20; // x19
  void **v22; // [xsp+0h] [xbp-80h] BYREF
  __int64 v23; // [xsp+8h] [xbp-78h]
  __int64 (__fastcall *v24)(int, id); // [xsp+10h] [xbp-70h]
  void *v25; // [xsp+18h] [xbp-68h]
  DLWNetworkStats *v26; // [xsp+20h] [xbp-60h]
  id v27; // [xsp+28h] [xbp-58h]

  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "properties"));
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSMutableDictionary dictionaryWithCapacity:](
           &OBJC_CLASS___NSMutableDictionary,
           "dictionaryWithCapacity:",
           (char *)objc_msgSend(v5, "count") + 5));
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "properties"));
  v22 = _NSConcreteStackBlock;
  v23 = 3254779904LL;
  v24 = sub_1000CB5F4;
  v25 = &unk_10071AE70;
  v26 = self;
  v8 = objc_retain(v6);
  v27 = v8;
  objc_msgSend(v7, "enumerateObjectsUsingBlock:", &v22);
  objc_release(v7);
  proxyInPerBytes = self->_proxyInPerBytes;
  directInPerBytes = self->_directInPerBytes;
  proxyOutPerBytes = self->_proxyOutPerBytes;
  directOutPerBytes = self->_directOutPerBytes;
  v13 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithDouble:](
            &OBJC_CLASS___NSNumber,
            "numberWithDouble:",
            self->_startTime,
            v22,
            v23,
            v24,
            v25,
            v26));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v8, "setObject:forKeyedSubscript:", v13, CFSTR("startTime"));
  objc_release(v13);
  v14 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithLongLong:](
            &OBJC_CLASS___NSNumber,
            "numberWithLongLong:",
            directInPerBytes + proxyInPerBytes));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v8, "setObject:forKeyedSubscript:", v14, CFSTR("inPerBytes"));
  objc_release(v14);
  v15 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithLongLong:](
            &OBJC_CLASS___NSNumber,
            "numberWithLongLong:",
            directOutPerBytes + proxyOutPerBytes));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v8, "setObject:forKeyedSubscript:", v15, CFSTR("outPerBytes"));
  objc_release(v15);
  if ( a3 )
    successes = 0;
  else
    successes = self->_successes;
  v17 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLongLong:](&OBJC_CLASS___NSNumber, "numberWithLongLong:", successes));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v8, "setObject:forKeyedSubscript:", v17, CFSTR("successes"));
  objc_release(v17);
  if ( a3 )
    failures = 0;
  else
    failures = self->_failures;
  v19 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLongLong:](&OBJC_CLASS___NSNumber, "numberWithLongLong:", failures));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v8, "setObject:forKeyedSubscript:", v19, CFSTR("failures"));
  objc_release(v19);
  v20 = -[NSMutableDictionary copy](v8, "copy");
  objc_release(v27);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v20);
}

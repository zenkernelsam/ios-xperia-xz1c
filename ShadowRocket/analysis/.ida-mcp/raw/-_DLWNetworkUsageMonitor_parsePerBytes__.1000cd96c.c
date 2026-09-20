// -[DLWNetworkUsageMonitor parsePerBytes:] @ 0x1000cd96c
id __cdecl -[DLWNetworkUsageMonitor parsePerBytes:](DLWNetworkUsageMonitor *self, SEL a2, id a3)
{
  id v4; // x20
  CFAbsoluteTime Current; // d8
  void *v6; // x21
  char *v7; // x22
  void *v8; // x23
  char *v9; // x24
  void *v10; // x21
  char *v11; // x22
  void *v12; // x23
  char *v13; // x25
  void *v14; // x21
  double v15; // d0
  __int64 v16; // x22
  NSNumber *v17; // x23
  NSNumber *v18; // x22
  void *v19; // x21
  void *v20; // x21

  v4 = objc_retain(a3);
  Current = CFAbsoluteTimeGetCurrent();
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("proxyOutBytes")));
  v7 = (char *)objc_msgSend(v6, "longLongValue");
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("directOutBytes")));
  v9 = &v7[(_QWORD)objc_msgSend(v8, "longLongValue")];
  objc_release(v8);
  objc_release(v6);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("proxyInBytes")));
  v11 = (char *)objc_msgSend(v10, "longLongValue");
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("directInBytes")));
  v13 = &v11[(_QWORD)objc_msgSend(v12, "longLongValue")];
  objc_release(v12);
  objc_release(v10);
  if ( self->_lastTime != 0.0 )
  {
    v14 = objc_msgSend(v4, "mutableCopy");
    v15 = Current - self->_lastTime;
    if ( v15 <= 0.0 )
      v15 = 0.01;
    v16 = (__int64)((double)(__int64)&v13[-self->_lastInBytes] / v15);
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithLongLong:](
              &OBJC_CLASS___NSNumber,
              "numberWithLongLong:",
              (__int64)((double)(__int64)&v9[-self->_lastOutBytes] / v15)));
    objc_msgSend(v14, "setObject:forKeyedSubscript:", v17, CFSTR("outPerBytes"));
    objc_release(v17);
    v18 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLongLong:](&OBJC_CLASS___NSNumber, "numberWithLongLong:", v16));
    objc_msgSend(v14, "setObject:forKeyedSubscript:", v18, CFSTR("inPerBytes"));
    objc_release(v18);
    objc_release(v4);
    v4 = v14;
  }
  self->_lastOutBytes = (signed __int64)v9;
  self->_lastInBytes = (signed __int64)v13;
  v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("outPerBytes")));
  self->_outPerBytes = (signed __int64)objc_msgSend(v19, "longLongValue");
  objc_release(v19);
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("inPerBytes")));
  self->_inPerBytes = (signed __int64)objc_msgSend(v20, "longLongValue");
  objc_release(v20);
  self->_lastTime = Current;
  return objc_autoreleaseReturnValue(v4);
}

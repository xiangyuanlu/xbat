CREATE TABLE `oplog` (
  `id` int(11) NOT NULL AUTO_INCREMENT COMMENT '主键自增id',
  `user` varchar(32) NOT NULL COMMENT '操作用户',
  `time` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '操作时间',
  `module` varchar(64) NOT NULL COMMENT '操作模块',
  `type` smallint(6) NOT NULL COMMENT '操作类型',
  `ip` varchar(16) NOT NULL COMMENT '来源IP',
  `desc` text COMMENT '操作描述',
  `result` smallint(6) NOT NULL COMMENT '操作结果',
  `args` text COMMENT '相关参数',
  PRIMARY KEY (`id`),
  KEY `IDX_oplog_User` (`user`),
  KEY `IDX_oplog_Time` (`time`)
) ENGINE=InnoDB AUTO_INCREMENT=76 DEFAULT CHARSET=utf8 COMMENT='操作日志'
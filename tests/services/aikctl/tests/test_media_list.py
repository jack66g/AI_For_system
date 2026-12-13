#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""AM-1: aikctl media list 单测（fixture mountinfo + 注册表；零真挂载）。

用法：python3 tests/services/aikctl/tests/test_media_list.py
（console 汇总目标调用；unittest 兼容 tests/packaging 风格。）
"""
import io
import os
import shutil
import sys
import tempfile
import unittest
from contextlib import redirect_stdout, redirect_stderr
from types import SimpleNamespace

sys.path.insert(0, os.path.abspath(
    os.path.join(os.path.dirname(__file__),
                 '..', '..', '..', '..', 'user', 'services')))
import importlib.util
from importlib.machinery import SourceFileLoader

_aikctl_path = os.path.abspath(os.path.join(
    os.path.dirname(__file__), '..', '..', '..', '..',
    'user', 'services', 'aikctl', 'aikctl'))
_loader = SourceFileLoader('aikctl', _aikctl_path)
_spec = importlib.util.spec_from_loader('aikctl', _loader)
aikctl = importlib.util.module_from_spec(_spec)
_loader.exec_module(aikctl)


class TestMediaList(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix='am-media-list-')
        self.mi = os.path.join(self.tmp, 'mountinfo')
        self.reg = os.path.join(self.tmp, 'reg')
        os.mkdir(self.reg)
        os.environ['AIK_MOUNTINFO'] = self.mi
        os.environ['AIK_AUTOMOUNT_REG'] = self.reg

    def tearDown(self):
        for k in ('AIK_MOUNTINFO', 'AIK_AUTOMOUNT_REG'):
            os.environ.pop(k, None)
        # 夹具用完即删（每跑一次不往临时目录泄漏 4 个 am-media-list-*）
        shutil.rmtree(self.tmp, ignore_errors=True)

    def rec(self, name, fstype):
        with io.open(os.path.join(self.reg, name + '.rec'), 'w',
                     encoding='utf-8') as fh:
            fh.write('version=1\nname=%s\ndev=sdb1\nmajmin=8:49\n'
                     'uid=1000\ngid=1000\nfstype=%s\nseat=1\n'
                     % (name, fstype))

    def run_list(self, mountinfo_body, json=False):
        with io.open(self.mi, 'w', encoding='utf-8') as fh:
            fh.write(mountinfo_body)
        out, err = io.StringIO(), io.StringIO()
        with redirect_stdout(out), redirect_stderr(err):
            rc = aikctl.cmd_media_list(SimpleNamespace(json=json))
        return rc, out.getvalue(), err.getvalue()

    def test_lists_media_depth1_with_rec(self):
        self.rec('我的U盘', 'vfat')
        rc, out, err = self.run_list(
            '36 35 98:0 / / rw,relatime - ext4 /dev/sda1 rw\n'
            '40 36 8:49 / /media/我的U盘 rw,nosuid,nodev,noexec - vfat '
            '/dev/sdb1 rw\n'
            '41 36 8:50 / /var/log rw - ext4 /dev/sda2 rw\n')
        self.assertEqual(rc, 0)
        rows = out.strip().split('\n')
        self.assertEqual(len(rows), 1)
        label, mount, fs, rw = rows[0].split('\t')
        self.assertEqual(label, '我的U盘')
        self.assertEqual(mount, '/media/我的U盘')
        self.assertEqual(fs, 'vfat')       # 注册表 fstype 优先
        self.assertEqual(rw, 'rw')         # opts 首段 rw → 非 ro

    def test_ro_flag_and_mountinfo_fs_fallback(self):
        # 无注册表记录（手工 mount 形态）：fs 取 mountinfo，ro 取选项
        rc, out, _ = self.run_list(
            '42 36 7:0 / /media/loop0 ro - ext4 /dev/loop0 ro\n')
        self.assertEqual(rc, 0)
        rows = out.strip().split('\n')
        label, _, fs, rw = rows[0].split('\t')
        self.assertEqual(len(rows), 1)
        self.assertEqual(label, 'loop0')
        self.assertEqual(fs, 'ext4')
        self.assertEqual(rw, 'ro')

    def test_escape_and_depth_filter(self):
        self.rec('USB 盘', 'vfat')
        rc, out, _ = self.run_list(
            '43 36 8:51 / /media/USB\\040盘 rw - vfat /dev/sdc1 rw\n'
            '44 36 8:52 / /media/ nested/rw - vfat /dev/sdd1 rw\n')
        self.assertEqual(rc, 0)
        rows = out.strip().split('\n')
        self.assertEqual(len(rows), 1)          # 深度 2 的被滤掉
        label, mount, _, _ = rows[0].split('\t')
        self.assertEqual(label, 'USB 盘')        # \040 还原
        self.assertEqual(mount, '/media/USB 盘')

    def test_json_and_empty(self):
        rc, out, err = self.run_list(
            '36 35 98:0 / / rw - ext4 /dev/sda1 rw\n')
        self.assertEqual(rc, 0)
        self.assertEqual(out, '')
        self.assertIn('没有挂载在 /media', err)
        rc, out, _ = self.run_list(
            '45 36 8:49 / /media/x rw - vfat /dev/sdb1 rw\n', json=True)
        self.assertEqual(rc, 0)
        self.assertIn('"label"', out)
        self.assertIn('"ro": false', out)


if __name__ == '__main__':
    unittest.main()

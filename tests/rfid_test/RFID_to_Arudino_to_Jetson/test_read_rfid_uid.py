from contextlib import closing
import sqlite3
import tempfile
import unittest
from pathlib import Path
from unittest.mock import Mock

from read_rfid_uid import (
    AUTHORIZED_UIDS,
    initialize_history,
    record_access,
    request_unlock,
)


class UnlockAuthorizationTests(unittest.TestCase):
    def test_authorized_uids_send_unlock_command(self):
        for uid in AUTHORIZED_UIDS:
            with self.subTest(uid=uid):
                connection = Mock()
                self.assertTrue(request_unlock(uid.lower(), connection))
                connection.write.assert_called_once_with(b"UNLOCK\n")

    def test_unauthorized_uid_does_not_send_unlock_command(self):
        connection = Mock()

        self.assertFalse(request_unlock("DEADBEEF", connection))
        connection.write.assert_not_called()


class AccessHistoryTests(unittest.TestCase):
    def setUp(self):
        self.temp_dir = tempfile.TemporaryDirectory()
        self.database_path = Path(self.temp_dir.name) / "access_history.db"
        initialize_history(self.database_path)

    def tearDown(self):
        self.temp_dir.cleanup()

    def test_records_authorized_and_denied_scans_with_timezone(self):
        record_access(self.database_path, "7CD1864F", True)
        record_access(self.database_path, "DEADBEEF", False)

        with closing(sqlite3.connect(self.database_path)) as connection:
            rows = connection.execute(
                "SELECT timestamp, uid, decision FROM access_history ORDER BY id"
            ).fetchall()

        self.assertEqual([row[1:] for row in rows], [
            ("7CD1864F", "AUTHORIZED"),
            ("DEADBEEF", "DENIED"),
        ])
        self.assertTrue(all("T" in row[0] and "+" in row[0] for row in rows))


if __name__ == "__main__":
    unittest.main()

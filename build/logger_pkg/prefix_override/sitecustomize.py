import sys
if sys.prefix == '/usr':
    sys.real_prefix = sys.prefix
    sys.prefix = sys.exec_prefix = '/home/nowwalk/Downloads/Drive_joy_ackermann/install/logger_pkg'

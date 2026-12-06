#ifndef COMMAND_LINE_HPP
#define COMMAND_LINE_HPP

namespace bolt
{
    enum LogLevel
    {
        LogLevelNormal,
        LogLevelVerbose,
    };

    struct CommandLineOptions
    {
        LogLevel log_level = {};
    };
} // namespace

#endif // COMMAND_LINE_HPP

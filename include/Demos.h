#pragma once

#include <string>

void runOrmBasicDemo(const std::string& databaseFile);
void runRelationshipDemo(const std::string& databaseFile);
void runRepositoryDemo(const std::string& databaseFile);
void runQueryDemo(const std::string& databaseFile);
void runAggregateDemo(const std::string& databaseFile);
void runJoinDemo(const std::string& databaseFile);
void runTransactionCommitDemo(const std::string& databaseFile);
void runTransactionRollbackDemo(const std::string& databaseFile);
void runWithoutTransactionDemo(const std::string& databaseFile);

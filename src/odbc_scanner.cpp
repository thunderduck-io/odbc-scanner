#include "odbc_scanner.hpp"

#include <stdexcept>
#include <string>

#include "capi_entry_point.hpp"
#include "registries.hpp"
#include "scanner_exception.hpp"

namespace odbcscanner {

//: The engine-lock opt-in setting (default false). Thunderduck's fork only.
//:
//: Upstream refuses every ODBC connection while `enable_external_access` is
//: false (VerifyExternalAccess in connection.cpp), and the engine lock sets
//: exactly that before user SQL. The driver manager talks to the server outside
//: DuckDB's file system, so the lock's `allowed_directories` never contained
//: ODBC requests anyway: without this setting, an Oracle/SQL Server catalog
//: cannot be queried under the lock at all. The default keeps upstream's
//: behaviour for everyone who does not set it.
static constexpr const char *LOCKED_ACCESS_OPTION = "odbc_allow_locked_access";

static void RegisterLockedAccessOption(Extension &extension, Context &context) {
	Factory &factory = context.GetFactory();
	auto option = duckdb::cxx::CustomOption::Create(factory);
	option.SetName(LOCKED_ACCESS_OPTION)
	    .SetType(factory.CreateType(LogicalTypeId::BOOLEAN))
	    .SetDefaultValue(factory.CreateValue(false))
	    .SetDescription("Allow ODBC connections while enable_external_access is false. Default false; "
	                    "the engine lock sets it for sessions that attach an ODBC catalog.");
	extension.Register(option);
}

static void Initialize(Extension &extension, Context &context) {
	Factory &factory = context.GetFactory();
	Registries::Initialize();
	RegisterLockedAccessOption(extension, context);
	OdbcBeginTransactionFunction::Register(extension, factory);
	OdbcCancelQueryFunction::Register(extension, factory);
	OdbcCloseFunction::Register(extension, factory);
	OdbcCommitFunction::Register(extension, factory);
	OdbcConnectFunction::Register(extension, factory);
	OdbcCopyFunction::Register(extension, factory);
	OdbcListDataSourcesFunction::Register(extension, factory);
	OdbcListDriversFunction::Register(extension, factory);
	OdbcQueryFunction::Register(extension, factory);
	OdbcRollbackFunction::Register(extension, factory);
}

} // namespace odbcscanner

void initiaize_odbc_scanner(duckdb::cxx::Extension &extension, duckdb::cxx::Context &context) {
	try {
		odbcscanner::Initialize(extension, context);
	} catch (std::exception &e) {
		throw duckdb::cxx::InvalidInputException("ODBC Scanner initialization failed: " + std::string(e.what()));
	}
}

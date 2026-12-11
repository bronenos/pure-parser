Pod::Spec.new do |s|
  s.name                  = 'PureParser'
  s.version               = '3.0.3'
  s.summary               = 'PureParser is a localization tool with condition-based markup language written in C++ with C and Swift wrappers.'
  s.description           = <<-DESC
PureParser is a tool that was designed to simplify adopting localizable strings when many conditions can change how those strings should read.
                       DESC

  s.author                = { 'bronenos' => 'stan@potemkin.me' }
  s.homepage              = 'https://github.com/bronenos/pure-parser'
  s.license               = { :type => 'MIT', :file => 'LICENSE' }

  s.source                = { :git => 'https://github.com/bronenos/pure-parser.git', :tag => "v#{s.version}" }
  s.source_files          = 'cpp_src/*.hpp', 'cpp_src/PureScanner.cpp', 'cpp_src/PureParser.cpp', 'c_wrapper/*.{hpp,h}', 'c_wrapper/pure_parser.cpp', 'swift_wrapper/PureParser.swift'
  s.public_header_files   = 'c_wrapper/pure_parser.h'
  s.private_header_files  = 'cpp_src/*.hpp'

  s.library               = 'c++'
  s.pod_target_xcconfig   = {
    'CLANG_CXX_LANGUAGE_STANDARD' => 'c++17',
    'GCC_WARN_INHIBIT_ALL_WARNINGS' => 'YES'
  }

  s.swift_versions         = ['5']

  s.ios.deployment_target     = '12.0'
  s.osx.deployment_target     = '10.13'
  s.watchos.deployment_target = '5.0'
  s.tvos.deployment_target    = '12.0'
end

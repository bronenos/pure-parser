#
# Be sure to run `pod lib lint PureParser.podspec' to ensure this is a
# valid spec before submitting.
#
# Any lines starting with a # are optional, but their use is encouraged
# To learn more about a Podspec see https://guides.cocoapods.org/syntax/podspec.html
#

Pod::Spec.new do |s|
  s.name                  = 'PureParser'
  s.version               = '1.0'
  s.summary               = 'PurePraser is a localization tool for C/C++.'
  s.description           = <<-DESC
PureParser is a tool that was designed to simplify the process of adopting the localizable strings if many conditions could cause those strings to look in different ways.
                       DESC

  s.author                = { 'JivoSite' => 'info@jivosite.com' }
  s.homepage              = 'https://jivochat.com'
  s.license               = { :type => 'MIT', :file => 'LICENSE' }

  s.source                = { :git => 'https://github.com/bronenos/PureParser.git', :branch => 'master' } #, :tag => s.version.to_s }
  s.source_files          = 'cpp_src/*.{hpp,cpp}', 'c_wrapper/*.{hpp,h,c}'
  s.public_header_files   = 'c_wrapper/pure_parser.h'
  s.private_header_files  = 'cpp_src/*.hpp'

  s.library               = 'c++'
  s.pod_target_xcconfig   = {
  	'CLANG_CXX_LANGUAGE_STANDARD' => 'c++17',
        'GCC_WARN_INHIBIT_ALL_WARNINGS' => 'YES'
  }

  s.ios.deployment_target = '10.0'
end

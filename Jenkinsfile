pipeline {

  agent any

  stages {
    stage ("Build") {
      steps {
        sh 'ninja'
      }
    }

    stage ("Test") {
      steps {
        sh './build/advent2026 -t -c'
      }
    }
  }

  post { 
    always { 
      cleanWs()
    }
  }
}
